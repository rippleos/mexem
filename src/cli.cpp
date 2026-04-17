#include "mexem/cli.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <thread>
#include <chrono>

extern "C" {
#include <cJSON.h>
}

namespace moss {
namespace mexem {

static const char* COLOR_RESET  = "\033[0m";
static const char* COLOR_GREEN  = "\033[32m";
static const char* COLOR_YELLOW = "\033[33m";
static const char* COLOR_RED    = "\033[31m";
static const char* COLOR_CYAN   = "\033[36m";
static const char* COLOR_GRAY   = "\033[90m";

static const char* health_color(NodeHealth h) {
    switch (h) {
        case NodeHealth::HEALTHY:  return COLOR_GREEN;
        case NodeHealth::DEGRADED: return COLOR_YELLOW;
        case NodeHealth::FAULT:    return COLOR_RED;
        default:                   return COLOR_GRAY;
    }
}

static std::string format_uptime(int64_t ms) {
    if (ms <= 0) return "-";
    int64_t seconds = ms / 1000;
    int64_t minutes = seconds / 60;
    int64_t hours = minutes / 60;
    int64_t days = hours / 24;

    std::ostringstream oss;
    if (days > 0) oss << days << "d ";
    if (hours % 24 > 0 || days > 0) oss << (hours % 24) << "h ";
    oss << (minutes % 60) << "m " << (seconds % 60) << "s";
    return oss.str();
}

int CLI::run(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    CliOptions opts = parse_args(argc, argv);

    if (opts.command.empty() || opts.command == "--help" || opts.command == "-h" || opts.command == "help") {
        print_usage();
        return 0;
    }

    if (opts.command == "start") {
        return cmd_start(opts);
    } else if (opts.command == "stop") {
        return cmd_stop(opts);
    } else if (opts.command == "status") {
        return cmd_status(opts);
    } else if (opts.command == "topo") {
        return cmd_topo(opts);
    } else if (opts.command == "check") {
        return cmd_check(opts);
    } else if (opts.command == "start-node") {
        return cmd_start_node(opts);
    } else if (opts.command == "stop-node") {
        return cmd_stop_node(opts);
    } else if (opts.command == "restart-node") {
        return cmd_restart_node(opts);
    } else if (opts.command == "info") {
        return cmd_info(opts);
    } else if (opts.command == "groups") {
        return cmd_groups(opts);
    } else if (opts.command == "group-info") {
        return cmd_group_info(opts);
    } else if (opts.command == "start-group") {
        return cmd_start_group(opts);
    } else if (opts.command == "stop-group") {
        return cmd_stop_group(opts);
    } else if (opts.command == "restart-group") {
        return cmd_restart_group(opts);
    } else {
        std::cerr << "Unknown command: " << opts.command << std::endl;
        print_usage();
        return 1;
    }
}

CliOptions CLI::parse_args(int argc, char* argv[]) const {
    CliOptions opts;
    opts.command = argv[1];

    int positional = 0;
    for (int i = 2; i < argc; i++) {
        if (std::strcmp(argv[i], "--no-cascade") == 0) {
            opts.no_cascade = true;
        } else if (std::strcmp(argv[i], "--force") == 0) {
            opts.force = true;
        } else if (std::strcmp(argv[i], "--json") == 0) {
            opts.json_output = true;
        } else if (std::strcmp(argv[i], "--watch") == 0) {
            opts.watch = true;
        } else if (std::strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            opts.timeout_sec = std::atoi(argv[++i]);
        } else if (argv[i][0] != '-') {
            if (positional == 0) {
                opts.config_path = argv[i];
            } else if (positional == 1) {
                opts.node_name = argv[i];
            }
            positional++;
        }
    }

    return opts;
}

void CLI::print_usage() const {
    std::cout << "mexem - MOSS Executor Manager\n\n"
              << "Usage: mexem <command> [options]\n\n"
              << "Commands:\n"
              << "  start <config>          Start all nodes from system config\n"
              << "  stop                    Stop all running nodes\n"
              << "  status                  Show status of all nodes\n"
              << "  topo                    Show dependency topology order\n"
              << "  check <config>          Validate a system config file\n"
              << "  start-node <name>       Start a specific node\n"
              << "  stop-node <name>        Stop a specific node\n"
              << "  restart-node <name>     Restart a specific node\n"
              << "  info <name>             Show detailed info for a node\n"
              << "  groups                  List all functional groups\n"
              << "  group-info <name>       Show detailed info for a group\n"
              << "  start-group <name>      Start all nodes in a group\n"
              << "  stop-group <name>       Stop all nodes in a group\n"
              << "  restart-group <name>    Restart all nodes in a group\n"
              << "\nOptions:\n"
              << "  --no-cascade            Don't cascade start/stop to dependents\n"
              << "  --force                 Force operation even if dependencies not met\n"
              << "  --timeout <sec>         Timeout in seconds (default: 30)\n"
              << "  --json                  Output in JSON format\n"
              << "  --watch                 Continuously refresh status (status command)\n";
}

int CLI::cmd_start(const CliOptions& opts) {
    if (opts.config_path.empty()) {
        std::cerr << "Error: config path required for 'start' command\n";
        return 1;
    }

    orchestrator_ = Orchestrator::create();

    if (!orchestrator_->load_system_config(opts.config_path)) {
        std::cerr << "Error: failed to load config: " << opts.config_path << std::endl;
        return 1;
    }

    std::cout << "Starting system..." << std::endl;
    if (!orchestrator_->start_all()) {
        std::cerr << "Error: failed to start all nodes" << std::endl;
        auto infos = orchestrator_->get_all_node_info();
        if (!opts.json_output) {
            print_status_table(infos);
        } else {
            print_status_json(infos);
        }
        return 1;
    }

    auto infos = orchestrator_->get_all_node_info();
    if (opts.json_output) {
        print_status_json(infos);
    } else {
        print_status_table(infos);
    }

    std::cout << "\nSystem state: " << orchestrator_state_to_string(orchestrator_->get_state()) << std::endl;
    return 0;
}

int CLI::cmd_stop(const CliOptions& opts) {
    if (orchestrator_) {
        // 有 orchestrator 实例，使用正常停止流程
        std::cout << "Stopping all nodes..." << std::endl;
        orchestrator_->stop_all();
        std::cout << "All nodes stopped." << std::endl;
        return 0;
    }

    // 没有 orchestrator，通过进程名停止已知的 MOSS 节点
    std::cout << "No orchestrator instance. Attempting to stop known MOSS nodes..." << std::endl;

    // 常见的 MOSS 节点进程名
    std::vector<std::string> known_nodes = {
        "perception_node",
        "localization_node",
        "planning_node",
        "control_node",
        "safety_monitor_node",
        "visualization_node"
    };

    bool any_stopped = false;
    for (const auto& node : known_nodes) {
        // 使用 pkill 停止进程
        std::string cmd = "pkill -f \"" + node + "\" 2>/dev/null || true";
        int ret = system(cmd.c_str());
        (void)ret;

        // 检查是否仍在运行
        std::string check_cmd = "pgrep -f \"" + node + "\" >/dev/null 2>&1";
        if (system(check_cmd.c_str()) != 0) {
            std::cout << "  Stopped: " << node << std::endl;
            any_stopped = true;
        }
    }

    if (any_stopped) {
        std::cout << "All known nodes stopped." << std::endl;
        return 0;
    } else {
        std::cout << "No running nodes found." << std::endl;
        return 0;
    }
}

int CLI::cmd_status(const CliOptions& opts) {
    if (opts.watch) {
        watch_status(opts);
        return 0;
    }

    if (!orchestrator_) {
        if (opts.json_output) {
            std::cout << "[]\n";
        } else {
            std::cout << "No orchestrator running. Start a system first with 'mexem start <config>'.\n";
        }
        return 0;
    }

    auto infos = orchestrator_->get_all_node_info();
    if (opts.json_output) {
        print_status_json(infos);
    } else {
        print_status_table(infos);
        std::cout << "\nSystem state: " << orchestrator_state_to_string(orchestrator_->get_state()) << std::endl;
    }
    return 0;
}

int CLI::cmd_topo(const CliOptions& opts) {
    if (opts.config_path.empty()) {
        if (orchestrator_) {
            auto order = orchestrator_->get_startup_order();
            std::cout << "Startup order:\n";
            for (size_t i = 0; i < order.size(); i++) {
                std::cout << "  " << (i + 1) << ". " << order[i] << "\n";
            }
            return 0;
        }
        std::cerr << "Error: config path required for 'topo' command\n";
        return 1;
    }

    auto temp_orch = Orchestrator::create();
    if (!temp_orch->load_system_config(opts.config_path)) {
        std::cerr << "Error: failed to load config: " << opts.config_path << std::endl;
        return 1;
    }

    auto order = temp_orch->get_startup_order();
    std::cout << "Startup order:\n";
    for (size_t i = 0; i < order.size(); i++) {
        auto deps = temp_orch->registry().get_dependencies(order[i]);
        std::cout << "  " << (i + 1) << ". " << order[i];
        if (!deps.empty()) {
            std::cout << " (depends on: ";
            for (size_t j = 0; j < deps.size(); j++) {
                if (j > 0) std::cout << ", ";
                std::cout << deps[j];
            }
            std::cout << ")";
        }
        std::cout << "\n";
    }
    return 0;
}

int CLI::cmd_check(const CliOptions& opts) {
    if (opts.config_path.empty()) {
        std::cerr << "Error: config path required for 'check' command\n";
        return 1;
    }

    auto temp_orch = Orchestrator::create();
    if (!temp_orch->load_system_config(opts.config_path)) {
        std::cerr << "Config validation FAILED: could not load config\n";
        return 1;
    }

    if (!temp_orch->validate_dependencies()) {
        std::cerr << "Config validation FAILED: dependency errors or cycles detected\n";
        return 1;
    }

    auto names = temp_orch->registry().get_all_node_names();
    std::cout << "Config validation PASSED\n";
    std::cout << "  System: " << names.size() << " nodes\n";

    auto order = temp_orch->get_startup_order();
    std::cout << "  Startup order: ";
    for (size_t i = 0; i < order.size(); i++) {
        if (i > 0) std::cout << " -> ";
        std::cout << order[i];
    }
    std::cout << std::endl;

    return 0;
}

int CLI::cmd_start_node(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: node name required for 'start-node' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    bool cascade = !opts.no_cascade;
    if (orchestrator_->start_node(opts.node_name, cascade)) {
        std::cout << "Node '" << opts.node_name << "' started successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to start node '" << opts.node_name << "'\n";
        return 1;
    }
}

int CLI::cmd_stop_node(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: node name required for 'stop-node' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    bool cascade = !opts.no_cascade;
    if (orchestrator_->stop_node(opts.node_name, cascade)) {
        std::cout << "Node '" << opts.node_name << "' stopped successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to stop node '" << opts.node_name << "'\n";
        return 1;
    }
}

int CLI::cmd_restart_node(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: node name required for 'restart-node' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    if (orchestrator_->restart_node(opts.node_name)) {
        std::cout << "Node '" << opts.node_name << "' restarted successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to restart node '" << opts.node_name << "'\n";
        return 1;
    }
}

int CLI::cmd_info(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: node name required for 'info' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    auto info = orchestrator_->get_node_info(opts.node_name);
    auto desc = orchestrator_->registry().get_descriptor(opts.node_name);

    if (opts.json_output) {
        cJSON* root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "name", info.name.c_str());
        cJSON_AddNumberToObject(root, "pid", info.pid);
        cJSON_AddStringToObject(root, "health", node_health_to_string(info.health));
        cJSON_AddStringToObject(root, "process_state", process_state_to_string(info.process_state));
        cJSON_AddNumberToObject(root, "restart_count", info.restart_count);
        cJSON_AddNumberToObject(root, "uptime_ms", info.uptime_ms);

        if (desc) {
            cJSON* deps = cJSON_CreateArray();
            for (const auto& d : desc->depends_on) {
                cJSON_AddItemToArray(deps, cJSON_CreateString(d.c_str()));
            }
            cJSON_AddItemToObject(root, "depends_on", deps);
            cJSON_AddBoolToObject(root, "respawn", desc->respawn);
            cJSON_AddBoolToObject(root, "required", desc->required);
        }

        char* json_str = cJSON_Print(root);
        std::cout << json_str << std::endl;
        cJSON_free(json_str);
        cJSON_Delete(root);
    } else {
        std::cout << "Node: " << info.name << "\n";
        std::cout << "  PID:            " << (info.pid > 0 ? std::to_string(info.pid) : "-") << "\n";
        std::cout << "  Health:         " << node_health_to_string(info.health) << "\n";
        std::cout << "  Process state:  " << process_state_to_string(info.process_state) << "\n";
        std::cout << "  Restarts:       " << info.restart_count << "\n";
        std::cout << "  Uptime:         " << format_uptime(info.uptime_ms) << "\n";

        if (desc) {
            std::cout << "  Executable:     " << desc->executable << "\n";
            if (!desc->depends_on.empty()) {
                std::cout << "  Dependencies:   ";
                for (size_t i = 0; i < desc->depends_on.size(); i++) {
                    if (i > 0) std::cout << ", ";
                    std::cout << desc->depends_on[i];
                }
                std::cout << "\n";
            }
            std::cout << "  Required:       " << (desc->required ? "yes" : "no") << "\n";
            std::cout << "  Respawn:        " << (desc->respawn ? "yes" : "no") << "\n";
        }
    }

    return 0;
}

int CLI::cmd_groups(const CliOptions& opts) {
    if (!orchestrator_) {
        std::cout << "No orchestrator running. Start a system first with 'mexem start <config>'.\n";
        return 0;
    }

    auto infos = orchestrator_->get_all_group_info();
    if (infos.empty()) {
        std::cout << "No groups registered.\n";
        return 0;
    }

    if (opts.json_output) {
        cJSON* root = cJSON_CreateArray();
        for (const auto& gi : infos) {
            cJSON* obj = cJSON_CreateObject();
            cJSON_AddStringToObject(obj, "name", gi.name.c_str());
            cJSON_AddStringToObject(obj, "state", group_state_to_string(gi.state));
            cJSON_AddNumberToObject(obj, "healthy_count", static_cast<double>(gi.healthy_count));
            cJSON_AddNumberToObject(obj, "total_count", static_cast<double>(gi.total_count));
            cJSON* nodes = cJSON_CreateArray();
            for (const auto& n : gi.node_names) {
                cJSON_AddItemToArray(nodes, cJSON_CreateString(n.c_str()));
            }
            cJSON_AddItemToObject(obj, "nodes", nodes);
            cJSON_AddItemToArray(root, obj);
        }
        char* json_str = cJSON_Print(root);
        std::cout << json_str << std::endl;
        cJSON_free(json_str);
        cJSON_Delete(root);
    } else {
        std::cout << std::left
                  << std::setw(20) << "Group"
                  << std::setw(12) << "State"
                  << std::setw(16) << "Healthy/Total"
                  << "Nodes"
                  << "\n";
        std::cout << std::string(66, '-') << "\n";

        for (const auto& gi : infos) {
            std::string health_str = std::to_string(gi.healthy_count) + "/" + std::to_string(gi.total_count);
            std::string nodes_str;
            for (size_t i = 0; i < gi.node_names.size(); i++) {
                if (i > 0) nodes_str += ", ";
                nodes_str += gi.node_names[i];
            }

            std::cout << std::left
                      << std::setw(20) << gi.name
                      << std::setw(12) << group_state_to_string(gi.state)
                      << std::setw(16) << health_str
                      << nodes_str
                      << "\n";
        }
    }

    return 0;
}

int CLI::cmd_group_info(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: group name required for 'group-info' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    auto gi = orchestrator_->get_group_info(opts.node_name);
    if (gi.total_count == 0 && !orchestrator_->registry().has_group(opts.node_name)) {
        std::cerr << "Error: group '" << opts.node_name << "' not found\n";
        return 1;
    }

    auto gdesc = orchestrator_->registry().get_group_descriptor(opts.node_name);

    if (opts.json_output) {
        cJSON* root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "name", gi.name.c_str());
        cJSON_AddStringToObject(root, "state", group_state_to_string(gi.state));
        cJSON_AddNumberToObject(root, "healthy_count", static_cast<double>(gi.healthy_count));
        cJSON_AddNumberToObject(root, "total_count", static_cast<double>(gi.total_count));
        cJSON* nodes = cJSON_CreateArray();
        for (const auto& n : gi.node_names) {
            cJSON_AddItemToArray(nodes, cJSON_CreateString(n.c_str()));
        }
        cJSON_AddItemToObject(root, "nodes", nodes);
        if (gdesc) {
            cJSON* deps = cJSON_CreateArray();
            for (const auto& d : gdesc->depends_on) {
                cJSON_AddItemToArray(deps, cJSON_CreateString(d.c_str()));
            }
            cJSON_AddItemToObject(root, "depends_on", deps);
        }
        char* json_str = cJSON_Print(root);
        std::cout << json_str << std::endl;
        cJSON_free(json_str);
        cJSON_Delete(root);
    } else {
        std::cout << "Group: " << gi.name << "\n";
        std::cout << "  State:          " << group_state_to_string(gi.state) << "\n";
        std::cout << "  Healthy:        " << gi.healthy_count << "/" << gi.total_count << "\n";
        std::cout << "  Nodes:          ";
        for (size_t i = 0; i < gi.node_names.size(); i++) {
            if (i > 0) std::cout << ", ";
            std::cout << gi.node_names[i];
        }
        std::cout << "\n";
        if (gdesc && !gdesc->depends_on.empty()) {
            std::cout << "  Dependencies:   ";
            for (size_t i = 0; i < gdesc->depends_on.size(); i++) {
                if (i > 0) std::cout << ", ";
                std::cout << gdesc->depends_on[i];
            }
            std::cout << "\n";
        }
    }

    return 0;
}

int CLI::cmd_start_group(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: group name required for 'start-group' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    if (orchestrator_->start_group(opts.node_name)) {
        std::cout << "Group '" << opts.node_name << "' started successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to start group '" << opts.node_name << "'\n";
        return 1;
    }
}

int CLI::cmd_stop_group(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: group name required for 'stop-group' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    if (orchestrator_->stop_group(opts.node_name)) {
        std::cout << "Group '" << opts.node_name << "' stopped successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to stop group '" << opts.node_name << "'\n";
        return 1;
    }
}

int CLI::cmd_restart_group(const CliOptions& opts) {
    if (opts.node_name.empty()) {
        std::cerr << "Error: group name required for 'restart-group' command\n";
        return 1;
    }

    if (!orchestrator_) {
        std::cerr << "Error: no orchestrator instance. Use 'start' first.\n";
        return 1;
    }

    if (orchestrator_->restart_group(opts.node_name)) {
        std::cout << "Group '" << opts.node_name << "' restarted successfully\n";
        return 0;
    } else {
        std::cerr << "Error: failed to restart group '" << opts.node_name << "'\n";
        return 1;
    }
}

void CLI::print_status_table(const std::vector<NodeRuntimeInfo>& infos) const {
    if (infos.empty()) {
        std::cout << "No nodes registered.\n";
        return;
    }

    std::cout << std::left
              << std::setw(20) << "Node"
              << std::setw(8)  << "PID"
              << std::setw(14) << "Process"
              << std::setw(12) << "Health"
              << std::setw(10) << "Restarts"
              << std::setw(14) << "Uptime"
              << "\n";

    std::cout << std::string(78, '-') << "\n";

    for (const auto& info : infos) {
        std::string pid_str = info.pid > 0 ? std::to_string(info.pid) : "-";
        std::string uptime_str = format_uptime(info.uptime_ms);

        std::cout << std::left
                  << std::setw(20) << info.name
                  << std::setw(8)  << pid_str
                  << std::setw(14) << process_state_to_string(info.process_state)
                  << health_color(info.health)
                  << std::setw(12) << node_health_to_string(info.health)
                  << COLOR_RESET
                  << std::setw(10) << info.restart_count
                  << std::setw(14) << uptime_str
                  << "\n";
    }
}

void CLI::print_status_json(const std::vector<NodeRuntimeInfo>& infos) const {
    cJSON* root = cJSON_CreateArray();
    for (const auto& info : infos) {
        cJSON* obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "name", info.name.c_str());
        cJSON_AddNumberToObject(obj, "pid", info.pid);
        cJSON_AddStringToObject(obj, "health", node_health_to_string(info.health));
        cJSON_AddStringToObject(obj, "process_state", process_state_to_string(info.process_state));
        cJSON_AddNumberToObject(obj, "restart_count", info.restart_count);
        cJSON_AddNumberToObject(obj, "uptime_ms", info.uptime_ms);
        cJSON_AddItemToArray(root, obj);
    }

    char* json_str = cJSON_Print(root);
    std::cout << json_str << std::endl;
    cJSON_free(json_str);
    cJSON_Delete(root);
}

void CLI::watch_status(const CliOptions& opts) const {
    while (true) {
        // ANSI escape: clear screen and move cursor to top
        std::cout << "\033[2J\033[H";

        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::cout << "mexem status - " << std::ctime(&time_t);

        if (!orchestrator_) {
            std::cout << "No orchestrator running.\n";
        } else {
            auto infos = orchestrator_->get_all_node_info();
            print_status_table(infos);
            std::cout << "\nSystem state: " << orchestrator_state_to_string(orchestrator_->get_state()) << std::endl;
        }

        std::cout << "\n(Press Ctrl+C to exit)" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

}  // namespace mexem
}  // namespace moss
