#ifndef MEXEM_ORCHESTRATOR_H
#define MEXEM_ORCHESTRATOR_H

#include "types.h"
#include "node_registry.h"
#include "status_monitor.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <chrono>

#include <mlaunch/mlaunch.h>
#include <mlog/mlog.h>

namespace moss {
namespace mexem {

class Orchestrator : public std::enable_shared_from_this<Orchestrator> {
public:
    static std::shared_ptr<Orchestrator> create();

    Orchestrator();
    ~Orchestrator();

    bool load_system_config(const std::string& config_path);
    bool load_system_config(const SystemConfig& config);

    bool start_all();
    void stop_all();

    bool start_node(const std::string& name, bool cascade = true);
    bool stop_node(const std::string& name, bool cascade = true);
    bool restart_node(const std::string& name);

    OrchestratorState get_state() const;
    NodeRuntimeInfo get_node_info(const std::string& name) const;
    std::vector<NodeRuntimeInfo> get_all_node_info() const;

    std::vector<std::string> get_startup_order() const;
    bool validate_dependencies() const;

    // Group operations
    bool start_group(const std::string& name);
    bool stop_group(const std::string& name);
    bool restart_group(const std::string& name);

    GroupRuntimeInfo get_group_info(const std::string& name) const;
    std::vector<GroupRuntimeInfo> get_all_group_info() const;
    std::vector<std::string> get_group_startup_order() const;

    NodeRegistry& registry() { return registry_; }
    const NodeRegistry& registry() const { return registry_; }

private:
    bool start_node_internal(const std::string& name);
    void stop_node_internal(const std::string& name);
    bool start_group_internal(const std::string& name);
    void stop_group_internal(const std::string& name);
    GroupState compute_group_state(const std::string& name) const;
    std::vector<std::string> get_cascade_stop_order(const std::string& name) const;
    void collect_dependents(const std::string& name, std::vector<std::string>& result,
                            std::set<std::string>& visited) const;
    bool wait_for_healthy(const std::string& name, int timeout_ms = 10000) const;
    mlaunch::NodeConfig to_mlaunch_config(const NodeDescriptor& desc) const;

    NodeRegistry registry_;
    std::shared_ptr<StatusMonitor> monitor_;
    std::map<std::string, std::shared_ptr<mlaunch::NodeLauncher>> launchers_;
    std::map<std::string, std::chrono::steady_clock::time_point> start_times_;
    std::vector<std::string> startup_order_;
    std::vector<std::string> group_startup_order_;
    OrchestratorState state_ = OrchestratorState::IDLE;
    SystemConfig system_config_;
    mutable std::mutex mutex_;

    std::shared_ptr<mlog::Logger> logger_;
};

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_ORCHESTRATOR_H
