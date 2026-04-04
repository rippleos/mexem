#ifndef MEXEM_TYPES_H
#define MEXEM_TYPES_H

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>

#include <mlaunch/types.h>

namespace moss {
namespace mexem {

enum class NodeHealth {
    UNKNOWN = 0,
    HEALTHY,
    DEGRADED,
    FAULT
};

enum class GroupState {
    STOPPED = 0,
    STARTING,
    RUNNING,
    PARTIAL,
    STOPPING,
    FAILED
};

enum class OrchestratorState {
    IDLE = 0,
    STARTING,
    RUNNING,
    PARTIAL,
    STOPPING,
    STOPPED,
    FAILED
};

struct GroupDescriptor {
    std::string name;
    std::vector<std::string> depends_on;
};

struct NodeDescriptor {
    std::string name;
    std::string executable;
    std::vector<std::string> arguments;
    std::vector<std::string> depends_on;
    bool respawn = false;
    uint32_t respawn_delay_ms = 1000;
    uint32_t respawn_max_attempts = 5;
    bool required = true;
    uint32_t node_id = 0;
    std::string group;
};

struct SystemConfig {
    std::string system_name;
    std::string domain_id;
    std::vector<NodeDescriptor> nodes;
    std::vector<GroupDescriptor> groups;
};

struct NodeRuntimeInfo {
    std::string name;
    int pid = 0;
    NodeHealth health = NodeHealth::UNKNOWN;
    mlaunch::NodeProcessState process_state = mlaunch::NodeProcessState::UNSTARTED;
    uint32_t restart_count = 0;
    uint64_t last_heartbeat_us = 0;
    int64_t uptime_ms = 0;
};

struct GroupRuntimeInfo {
    std::string name;
    GroupState state = GroupState::STOPPED;
    std::vector<std::string> node_names;
    size_t healthy_count = 0;
    size_t total_count = 0;
};

inline const char* node_health_to_string(NodeHealth h) {
    switch (h) {
        case NodeHealth::UNKNOWN:  return "UNKNOWN";
        case NodeHealth::HEALTHY:  return "HEALTHY";
        case NodeHealth::DEGRADED: return "DEGRADED";
        case NodeHealth::FAULT:    return "FAULT";
        default:                   return "UNKNOWN";
    }
}

inline const char* orchestrator_state_to_string(OrchestratorState s) {
    switch (s) {
        case OrchestratorState::IDLE:     return "IDLE";
        case OrchestratorState::STARTING: return "STARTING";
        case OrchestratorState::RUNNING:  return "RUNNING";
        case OrchestratorState::PARTIAL:  return "PARTIAL";
        case OrchestratorState::STOPPING: return "STOPPING";
        case OrchestratorState::STOPPED:  return "STOPPED";
        case OrchestratorState::FAILED:   return "FAILED";
        default:                          return "UNKNOWN";
    }
}

inline const char* group_state_to_string(GroupState s) {
    switch (s) {
        case GroupState::STOPPED:  return "STOPPED";
        case GroupState::STARTING: return "STARTING";
        case GroupState::RUNNING:  return "RUNNING";
        case GroupState::PARTIAL:  return "PARTIAL";
        case GroupState::STOPPING: return "STOPPING";
        case GroupState::FAILED:   return "FAILED";
        default:                   return "UNKNOWN";
    }
}

inline const char* process_state_to_string(mlaunch::NodeProcessState s) {
    switch (s) {
        case mlaunch::NodeProcessState::UNSTARTED:           return "UNSTARTED";
        case mlaunch::NodeProcessState::STARTING:            return "STARTING";
        case mlaunch::NodeProcessState::RUNNING:             return "RUNNING";
        case mlaunch::NodeProcessState::RESPAWNING:          return "RESPAWNING";
        case mlaunch::NodeProcessState::STOPPING:            return "STOPPING";
        case mlaunch::NodeProcessState::STOPPED:             return "STOPPED";
        case mlaunch::NodeProcessState::FAILED:              return "FAILED";
        case mlaunch::NodeProcessState::MAX_RESPAWN_EXCEEDED: return "MAX_RESPAWN";
        default:                                             return "UNKNOWN";
    }
}

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_TYPES_H
