#include "mexem/orchestrator.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <thread>

extern "C" {
#include <cJSON.h>
}

namespace moss {
namespace mexem {

std::shared_ptr<Orchestrator> Orchestrator::create() {
    return std::make_shared<Orchestrator>();
}

Orchestrator::Orchestrator()
    : monitor_(std::make_shared<StatusMonitor>()) {
    mlog::LoggerConfig log_config;
    log_config.name = "mexem";
    log_config.level = mlog::LogLevel::Info;
    log_config.async = false;
    logger_ = mlog::LoggerFactory::instance().create_logger(log_config);
}

Orchestrator::~Orchestrator() {
    stop_all();
}

bool Orchestrator::load_system_config(const std::string& config_path) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        logger_->error("Cannot open config file: {}", config_path);
        return false;
    }

    std::stringstream ss;
    ss << file.rdbuf();
    std::string content = ss.str();

    cJSON* root = cJSON_Parse(content.c_str());
    if (!root) {
        logger_->error("Failed to parse JSON config");
        return false;
    }

    SystemConfig config;

    cJSON* sys_name = cJSON_GetObjectItem(root, "system_name");
    if (cJSON_IsString(sys_name)) {
        config.system_name = sys_name->valuestring;
    }

    cJSON* domain = cJSON_GetObjectItem(root, "domain_id");
    if (cJSON_IsString(domain)) {
        config.domain_id = domain->valuestring;
    }

    cJSON* nodes = cJSON_GetObjectItem(root, "nodes");
    if (cJSON_IsArray(nodes)) {
        cJSON* node = nullptr;
        uint32_t node_id_counter = 1;
        cJSON_ArrayForEach(node, nodes) {
            NodeDescriptor desc;

            cJSON* name = cJSON_GetObjectItem(node, "name");
            if (cJSON_IsString(name)) {
                desc.name = name->valuestring;
            }

            cJSON* exec = cJSON_GetObjectItem(node, "executable");
            if (cJSON_IsString(exec)) {
                desc.executable = exec->valuestring;
            }

            cJSON* args = cJSON_GetObjectItem(node, "arguments");
            if (cJSON_IsArray(args)) {
                cJSON* arg = nullptr;
                cJSON_ArrayForEach(arg, args) {
                    if (cJSON_IsString(arg)) {
                        desc.arguments.push_back(arg->valuestring);
                    }
                }
            }

            cJSON* deps = cJSON_GetObjectItem(node, "depends_on");
            if (cJSON_IsArray(deps)) {
                cJSON* dep = nullptr;
                cJSON_ArrayForEach(dep, deps) {
                    if (cJSON_IsString(dep)) {
                        desc.depends_on.push_back(dep->valuestring);
                    }
                }
            }

            cJSON* respawn = cJSON_GetObjectItem(node, "respawn");
            if (cJSON_IsBool(respawn)) {
                desc.respawn = cJSON_IsTrue(respawn);
            }

            cJSON* respawn_delay = cJSON_GetObjectItem(node, "respawn_delay_ms");
            if (cJSON_IsNumber(respawn_delay)) {
                desc.respawn_delay_ms = static_cast<uint32_t>(respawn_delay->valueint);
            }

            cJSON* respawn_max = cJSON_GetObjectItem(node, "respawn_max_attempts");
            if (cJSON_IsNumber(respawn_max)) {
                desc.respawn_max_attempts = static_cast<uint32_t>(respawn_max->valueint);
            }

            cJSON* required = cJSON_GetObjectItem(node, "required");
            if (cJSON_IsBool(required)) {
                desc.required = cJSON_IsTrue(required);
            }

            cJSON* nid = cJSON_GetObjectItem(node, "node_id");
            if (cJSON_IsNumber(nid)) {
                desc.node_id = static_cast<uint32_t>(nid->valueint);
            } else {
                desc.node_id = node_id_counter;
            }
            node_id_counter++;

            cJSON* grp = cJSON_GetObjectItem(node, "group");
            if (cJSON_IsString(grp)) {
                desc.group = grp->valuestring;
            }

            if (!desc.name.empty() && !desc.executable.empty()) {
                config.nodes.push_back(std::move(desc));
            }
        }
    }

    // Parse groups array (optional)
    cJSON* groups = cJSON_GetObjectItem(root, "groups");
    if (cJSON_IsArray(groups)) {
        cJSON* grp = nullptr;
        cJSON_ArrayForEach(grp, groups) {
            GroupDescriptor gd;
            cJSON* gname = cJSON_GetObjectItem(grp, "name");
            if (cJSON_IsString(gname)) {
                gd.name = gname->valuestring;
            }
            cJSON* gdeps = cJSON_GetObjectItem(grp, "depends_on");
            if (cJSON_IsArray(gdeps)) {
                cJSON* gdep = nullptr;
                cJSON_ArrayForEach(gdep, gdeps) {
                    if (cJSON_IsString(gdep)) {
                        gd.depends_on.push_back(gdep->valuestring);
                    }
                }
            }
            if (!gd.name.empty()) {
                config.groups.push_back(std::move(gd));
            }
        }
    }

    cJSON_Delete(root);
    return load_system_config(config);
}

bool Orchestrator::load_system_config(const SystemConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (state_ != OrchestratorState::IDLE && state_ != OrchestratorState::STOPPED) {
        logger_->error("Cannot load config in state: {}", orchestrator_state_to_string(state_));
        return false;
    }

    system_config_ = config;
    registry_.clear();
    launchers_.clear();

    // Register groups
    for (const auto& grp : config.groups) {
        if (!registry_.register_group(grp)) {
            logger_->error("Duplicate group name: {}", grp.name);
            return false;
        }
    }

    // Register nodes (node_to_group_ is populated from node.group field)
    for (const auto& node : config.nodes) {
        if (!registry_.register_node(node.name, node)) {
            logger_->error("Duplicate node name: {}", node.name);
            return false;
        }
    }

    // If no groups defined, synthesize implicit group deps from cross-group node deps
    if (config.groups.empty()) {
        // Collect implicit groups from node.group fields
        std::map<std::string, std::set<std::string>> implicit_deps;
        for (const auto& node : config.nodes) {
            std::string g = node.group.empty() ? "__default__" : node.group;
            if (!registry_.has_group(g)) {
                GroupDescriptor gd;
                gd.name = g;
                registry_.register_group(gd);
            }
            implicit_deps[g];  // ensure entry exists
        }

        // Synthesize cross-group dependencies
        for (const auto& node : config.nodes) {
            std::string node_group = node.group.empty() ? "__default__" : node.group;
            for (const auto& dep : node.depends_on) {
                auto dep_desc = registry_.get_descriptor(dep);
                if (dep_desc) {
                    std::string dep_group = dep_desc->group.empty() ? "__default__" : dep_desc->group;
                    if (dep_group != node_group) {
                        implicit_deps[node_group].insert(dep_group);
                    }
                }
            }
        }

        // Register synthesized group deps
        for (const auto& [gname, gdeps] : implicit_deps) {
            auto gdesc = registry_.get_group_descriptor(gname);
            if (gdesc && gdesc->depends_on.empty() && !gdeps.empty()) {
                GroupDescriptor updated = *gdesc;
                updated.depends_on.assign(gdeps.begin(), gdeps.end());
                // Re-register with deps (clear+register since no update method)
                registry_.clear();
                // Re-register everything
                for (const auto& grp2 : config.groups) {
                    registry_.register_group(grp2);
                }
                for (const auto& nd : config.nodes) {
                    registry_.register_node(nd.name, nd);
                }
                // Register the implicit groups with deps
                for (const auto& [gn, gd] : implicit_deps) {
                    GroupDescriptor ggd;
                    ggd.name = gn;
                    ggd.depends_on.assign(gd.begin(), gd.end());
                    registry_.register_group(ggd);
                }
                break;
            }
        }
    }

    if (!registry_.validate()) {
        logger_->error("Dependency validation failed: missing dependency");
        return false;
    }

    if (registry_.has_cycle()) {
        logger_->error("Cycle detected in dependency graph");
        return false;
    }

    if (registry_.group_count() > 0 && !registry_.validate_groups()) {
        logger_->error("Group dependency validation failed");
        return false;
    }

    if (registry_.has_group_cycle()) {
        logger_->error("Cycle detected in group dependency graph");
        return false;
    }

    startup_order_ = registry_.topological_sort();
    group_startup_order_ = registry_.group_topological_sort();
    logger_->info("Loaded system '{}' with {} nodes, {} groups",
                  config.system_name, config.nodes.size(), registry_.group_count());

    if (!monitor_->init(config.nodes)) {
        logger_->warn("StatusMonitor init failed, health monitoring disabled");
    }

    state_ = OrchestratorState::IDLE;
    return true;
}

bool Orchestrator::start_all() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (state_ != OrchestratorState::IDLE && state_ != OrchestratorState::STOPPED) {
        logger_->error("Cannot start_all in state: {}", orchestrator_state_to_string(state_));
        return false;
    }

    state_ = OrchestratorState::STARTING;
    logger_->info("Starting all nodes in dependency order...");

    monitor_->start();

    // Build a set of started nodes
    std::set<std::string> started;

    // If we have groups, iterate by group order
    if (!group_startup_order_.empty()) {
        for (const auto& group_name : group_startup_order_) {
            auto group_nodes = registry_.get_nodes_in_group(group_name);
            // Sort group nodes by startup_order_ position
            std::sort(group_nodes.begin(), group_nodes.end(),
                [this](const std::string& a, const std::string& b) {
                    auto ia = std::find(startup_order_.begin(), startup_order_.end(), a);
                    auto ib = std::find(startup_order_.begin(), startup_order_.end(), b);
                    return ia < ib;
                });

            for (const auto& name : group_nodes) {
                if (!started.count(name)) {
                    if (!start_node_internal(name)) {
                        logger_->error("Failed to start node: {}", name);
                        state_ = OrchestratorState::FAILED;
                        return false;
                    }
                    started.insert(name);
                }
            }
        }
    } else {
        for (const auto& name : startup_order_) {
            if (!start_node_internal(name)) {
                logger_->error("Failed to start node: {}", name);
                state_ = OrchestratorState::FAILED;
                return false;
            }
        }
    }

    bool all_healthy = true;
    bool any_healthy = false;
    for (const auto& name : startup_order_) {
        if (wait_for_healthy(name, 10000)) {
            any_healthy = true;
        } else {
            auto desc = registry_.get_descriptor(name);
            if (desc && desc->required) {
                logger_->error("Required node '{}' did not become healthy", name);
                all_healthy = false;
            } else {
                logger_->warn("Optional node '{}' did not become healthy", name);
            }
        }
    }

    if (all_healthy) {
        state_ = OrchestratorState::RUNNING;
        logger_->info("All nodes started successfully");
    } else if (any_healthy) {
        state_ = OrchestratorState::PARTIAL;
        logger_->warn("Some nodes failed to start, system running in PARTIAL state");
    } else {
        state_ = OrchestratorState::FAILED;
        logger_->error("No nodes started successfully");
        return false;
    }

    return true;
}

void Orchestrator::stop_all() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (state_ == OrchestratorState::IDLE || state_ == OrchestratorState::STOPPED) {
        return;
    }

    state_ = OrchestratorState::STOPPING;
    logger_->info("Stopping all nodes in reverse dependency order...");

    std::vector<std::string> reverse_order = startup_order_;
    std::reverse(reverse_order.begin(), reverse_order.end());

    for (const auto& name : reverse_order) {
        stop_node_internal(name);
    }

    monitor_->stop();
    state_ = OrchestratorState::STOPPED;
    logger_->info("All nodes stopped");
}

bool Orchestrator::start_node(const std::string& name, bool cascade) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!registry_.has_node(name)) {
        logger_->error("Node '{}' not found", name);
        return false;
    }

    // Check dependencies are healthy
    auto deps = registry_.get_dependencies(name);
    for (const auto& dep : deps) {
        NodeHealth dep_health = monitor_->get_health(dep);
        if (dep_health != NodeHealth::HEALTHY && dep_health != NodeHealth::DEGRADED) {
            logger_->error("Dependency '{}' of '{}' is not healthy (health: {})",
                           dep, name, node_health_to_string(dep_health));
            return false;
        }
    }

    if (!start_node_internal(name)) {
        return false;
    }

    if (!wait_for_healthy(name, 10000)) {
        auto desc = registry_.get_descriptor(name);
        if (desc && desc->required) {
            logger_->error("Node '{}' did not become healthy within timeout", name);
            return false;
        }
        logger_->warn("Optional node '{}' did not become healthy within timeout", name);
    }

    if (state_ == OrchestratorState::IDLE || state_ == OrchestratorState::STOPPED) {
        state_ = OrchestratorState::PARTIAL;
    }

    return true;
}

bool Orchestrator::stop_node(const std::string& name, bool cascade) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!registry_.has_node(name)) {
        logger_->error("Node '{}' not found", name);
        return false;
    }

    if (cascade) {
        std::vector<std::string> stop_order;
        std::set<std::string> visited;
        collect_dependents(name, stop_order, visited);

        for (const auto& dep_name : stop_order) {
            stop_node_internal(dep_name);
        }
    }

    stop_node_internal(name);
    return true;
}

bool Orchestrator::restart_node(const std::string& name) {
    stop_node(name, false);
    return start_node(name, false);
}

OrchestratorState Orchestrator::get_state() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

NodeRuntimeInfo Orchestrator::get_node_info(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    NodeRuntimeInfo info;
    info.name = name;
    info.health = monitor_->get_health(name);

    auto it = launchers_.find(name);
    if (it != launchers_.end()) {
        auto proc_info = it->second->get_info();
        info.pid = proc_info.pid;
        info.process_state = proc_info.state;
        info.restart_count = proc_info.restart_count;
    }

    auto st_it = start_times_.find(name);
    if (st_it != start_times_.end() && info.pid > 0) {
        auto elapsed = std::chrono::steady_clock::now() - st_it->second;
        info.uptime_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
    }

    return info;
}

std::vector<NodeRuntimeInfo> Orchestrator::get_all_node_info() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<NodeRuntimeInfo> result;
    auto names = registry_.get_all_node_names();
    for (const auto& name : names) {
        NodeRuntimeInfo info;
        info.name = name;
        info.health = monitor_->get_health(name);

        auto it = launchers_.find(name);
        if (it != launchers_.end()) {
            auto proc_info = it->second->get_info();
            info.pid = proc_info.pid;
            info.process_state = proc_info.state;
            info.restart_count = proc_info.restart_count;
        }

        auto st_it = start_times_.find(name);
        if (st_it != start_times_.end() && info.pid > 0) {
            auto elapsed = std::chrono::steady_clock::now() - st_it->second;
            info.uptime_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
        }

        result.push_back(std::move(info));
    }
    return result;
}

std::vector<std::string> Orchestrator::get_startup_order() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return startup_order_;
}

bool Orchestrator::validate_dependencies() const {
    return registry_.validate() && !registry_.has_cycle();
}

bool Orchestrator::start_node_internal(const std::string& name) {
    auto desc = registry_.get_descriptor(name);
    if (!desc) {
        return false;
    }

    auto it = launchers_.find(name);
    if (it != launchers_.end()) {
        auto state = it->second->get_state();
        if (state == mlaunch::LaunchState::RUNNING || state == mlaunch::LaunchState::STARTING) {
            logger_->warn("Node '{}' is already running or starting", name);
            return true;
        }
        it->second->destroy();
    }

    auto launcher = mlaunch::NodeLauncher::create();
    mlaunch::NodeConfig mconfig = to_mlaunch_config(*desc);

    if (!launcher->load_config(mconfig)) {
        logger_->error("Failed to load config for node '{}'", name);
        return false;
    }

    if (!launcher->start_node()) {
        logger_->error("Failed to start node '{}'", name);
        return false;
    }

    launchers_[name] = launcher;
    start_times_[name] = std::chrono::steady_clock::now();
    logger_->info("Started node '{}'", name);
    return true;
}

void Orchestrator::stop_node_internal(const std::string& name) {
    auto it = launchers_.find(name);
    if (it != launchers_.end()) {
        it->second->stop_node();
        it->second->destroy();
        launchers_.erase(it);
        start_times_.erase(name);
        logger_->info("Stopped node '{}'", name);
    }
}

std::vector<std::string> Orchestrator::get_cascade_stop_order(const std::string& name) const {
    std::vector<std::string> result;
    std::set<std::string> visited;
    collect_dependents(name, result, visited);
    return result;
}

void Orchestrator::collect_dependents(const std::string& name,
                                       std::vector<std::string>& result,
                                       std::set<std::string>& visited) const {
    if (visited.count(name)) {
        return;
    }
    visited.insert(name);

    auto dependents = registry_.get_dependents(name);
    for (const auto& dep : dependents) {
        collect_dependents(dep, result, visited);
    }

    result.push_back(name);
}

bool Orchestrator::wait_for_healthy(const std::string& name, int timeout_ms) const {
    auto start = std::chrono::steady_clock::now();
    while (true) {
        NodeHealth health = monitor_->get_health(name);
        if (health == NodeHealth::HEALTHY || health == NodeHealth::DEGRADED) {
            return true;
        }

        auto elapsed = std::chrono::steady_clock::now() - start;
        if (std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() > timeout_ms) {
            return false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

mlaunch::NodeConfig Orchestrator::to_mlaunch_config(const NodeDescriptor& desc) const {
    mlaunch::NodeConfig config;
    config.name = desc.name;
    config.executable = desc.executable;
    config.arguments = desc.arguments;
    config.depends_on = desc.depends_on;
    config.respawn = desc.respawn;
    config.respawn_delay_ms = desc.respawn_delay_ms;
    config.respawn_max_attempts = desc.respawn_max_attempts;
    config.required = desc.required;
    config.domain_id = system_config_.domain_id;
    return config;
}

bool Orchestrator::start_group(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    return start_group_internal(name);
}

bool Orchestrator::stop_group(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    stop_group_internal(name);
    return true;
}

bool Orchestrator::restart_group(const std::string& name) {
    stop_group(name);
    return start_group(name);
}

bool Orchestrator::start_group_internal(const std::string& name) {
    if (!registry_.has_group(name)) {
        logger_->error("Group '{}' not found", name);
        return false;
    }

    // Check group dependencies are running
    auto gdesc = registry_.get_group_descriptor(name);
    if (gdesc) {
        for (const auto& dep : gdesc->depends_on) {
            auto dep_state = compute_group_state(dep);
            if (dep_state != GroupState::RUNNING) {
                logger_->error("Group dependency '{}' is not RUNNING (state: {})",
                               dep, group_state_to_string(dep_state));
                return false;
            }
        }
    }

    auto nodes = registry_.get_nodes_in_group(name);
    // Sort by startup order
    std::sort(nodes.begin(), nodes.end(),
        [this](const std::string& a, const std::string& b) {
            auto ia = std::find(startup_order_.begin(), startup_order_.end(), a);
            auto ib = std::find(startup_order_.begin(), startup_order_.end(), b);
            return ia < ib;
        });

    for (const auto& n : nodes) {
        auto it = launchers_.find(n);
        if (it != launchers_.end()) {
            auto st = it->second->get_state();
            if (st == mlaunch::LaunchState::RUNNING || st == mlaunch::LaunchState::STARTING) {
                continue;
            }
        }
        if (!start_node_internal(n)) {
            logger_->error("Failed to start node '{}' in group '{}'", n, name);
            return false;
        }
    }

    if (state_ == OrchestratorState::IDLE || state_ == OrchestratorState::STOPPED) {
        state_ = OrchestratorState::PARTIAL;
    }

    logger_->info("Started group '{}'", name);
    return true;
}

void Orchestrator::stop_group_internal(const std::string& name) {
    auto nodes = registry_.get_nodes_in_group(name);
    // Reverse startup order for stopping
    std::sort(nodes.begin(), nodes.end(),
        [this](const std::string& a, const std::string& b) {
            auto ia = std::find(startup_order_.begin(), startup_order_.end(), a);
            auto ib = std::find(startup_order_.begin(), startup_order_.end(), b);
            return ia > ib;
        });

    for (const auto& n : nodes) {
        stop_node_internal(n);
    }

    logger_->info("Stopped group '{}'", name);
}

GroupState Orchestrator::compute_group_state(const std::string& name) const {
    auto nodes = registry_.get_nodes_in_group(name);
    if (nodes.empty()) {
        return GroupState::STOPPED;
    }

    bool any_starting = false;
    bool any_stopping = false;
    bool any_healthy = false;
    bool any_running = false;
    bool all_failed_or_stopped = true;

    for (const auto& n : nodes) {
        auto it = launchers_.find(n);
        if (it == launchers_.end()) {
            all_failed_or_stopped = false;
            continue;
        }

        auto st = it->second->get_state();
        if (st == mlaunch::LaunchState::STARTING) {
            any_starting = true;
            all_failed_or_stopped = false;
        } else if (st == mlaunch::LaunchState::STOPPING) {
            any_stopping = true;
            all_failed_or_stopped = false;
        } else if (st == mlaunch::LaunchState::RUNNING) {
            any_running = true;
            all_failed_or_stopped = false;
            auto health = monitor_->get_health(n);
            if (health == NodeHealth::HEALTHY || health == NodeHealth::DEGRADED) {
                any_healthy = true;
            }
        } else if (st == mlaunch::LaunchState::FAILED || st == mlaunch::LaunchState::STOPPED) {
            // stays all_failed_or_stopped only if all are in these states
        } else {
            all_failed_or_stopped = false;
        }
    }

    if (any_starting) return GroupState::STARTING;
    if (any_stopping) return GroupState::STOPPING;
    if (any_healthy) {
        // Check if all running nodes are healthy
        bool all_healthy = true;
        for (const auto& n : nodes) {
            auto it = launchers_.find(n);
            if (it != launchers_.end() && it->second->get_state() == mlaunch::LaunchState::RUNNING) {
                auto health = monitor_->get_health(n);
                if (health != NodeHealth::HEALTHY && health != NodeHealth::DEGRADED) {
                    all_healthy = false;
                }
            }
        }
        return all_healthy ? GroupState::RUNNING : GroupState::PARTIAL;
    }
    if (any_running) return GroupState::PARTIAL;
    if (all_failed_or_stopped) return GroupState::STOPPED;
    return GroupState::STOPPED;
}

GroupRuntimeInfo Orchestrator::get_group_info(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    GroupRuntimeInfo info;
    info.name = name;
    info.state = compute_group_state(name);
    info.node_names = registry_.get_nodes_in_group(name);
    info.total_count = info.node_names.size();

    for (const auto& n : info.node_names) {
        auto health = monitor_->get_health(n);
        if (health == NodeHealth::HEALTHY || health == NodeHealth::DEGRADED) {
            info.healthy_count++;
        }
    }

    return info;
}

std::vector<GroupRuntimeInfo> Orchestrator::get_all_group_info() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<GroupRuntimeInfo> result;
    auto names = registry_.get_all_group_names();
    for (const auto& name : names) {
        GroupRuntimeInfo info;
        info.name = name;
        info.state = compute_group_state(name);
        info.node_names = registry_.get_nodes_in_group(name);
        info.total_count = info.node_names.size();

        for (const auto& n : info.node_names) {
            auto health = monitor_->get_health(n);
            if (health == NodeHealth::HEALTHY || health == NodeHealth::DEGRADED) {
                info.healthy_count++;
            }
        }

        result.push_back(std::move(info));
    }
    return result;
}

std::vector<std::string> Orchestrator::get_group_startup_order() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return group_startup_order_;
}

}  // namespace mexem
}  // namespace moss
