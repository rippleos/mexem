#include "mexem/types.h"
#include <iostream>
#include <cassert>
#include <cstring>

using namespace moss::mexem;
using namespace moss::mlaunch;

void test_node_health_strings() {
    assert(std::strcmp(node_health_to_string(NodeHealth::UNKNOWN), "UNKNOWN") == 0);
    assert(std::strcmp(node_health_to_string(NodeHealth::HEALTHY), "HEALTHY") == 0);
    assert(std::strcmp(node_health_to_string(NodeHealth::DEGRADED), "DEGRADED") == 0);
    assert(std::strcmp(node_health_to_string(NodeHealth::FAULT), "FAULT") == 0);
    std::cout << "test_node_health_strings passed" << std::endl;
}

void test_orchestrator_state_strings() {
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::IDLE), "IDLE") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::STARTING), "STARTING") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::RUNNING), "RUNNING") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::PARTIAL), "PARTIAL") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::STOPPING), "STOPPING") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::STOPPED), "STOPPED") == 0);
    assert(std::strcmp(orchestrator_state_to_string(OrchestratorState::FAILED), "FAILED") == 0);
    std::cout << "test_orchestrator_state_strings passed" << std::endl;
}

void test_process_state_strings() {
    assert(std::strcmp(process_state_to_string(NodeProcessState::UNSTARTED), "UNSTARTED") == 0);
    assert(std::strcmp(process_state_to_string(NodeProcessState::STARTING), "STARTING") == 0);
    assert(std::strcmp(process_state_to_string(NodeProcessState::RUNNING), "RUNNING") == 0);
    assert(std::strcmp(process_state_to_string(NodeProcessState::STOPPED), "STOPPED") == 0);
    assert(std::strcmp(process_state_to_string(NodeProcessState::FAILED), "FAILED") == 0);
    std::cout << "test_process_state_strings passed" << std::endl;
}

void test_node_descriptor_defaults() {
    NodeDescriptor desc;
    assert(desc.name.empty());
    assert(desc.executable.empty());
    assert(desc.arguments.empty());
    assert(desc.depends_on.empty());
    assert(desc.respawn == false);
    assert(desc.respawn_delay_ms == 1000);
    assert(desc.respawn_max_attempts == 5);
    assert(desc.required == true);
    assert(desc.node_id == 0);
    assert(desc.group.empty());
    std::cout << "test_node_descriptor_defaults passed" << std::endl;
}

void test_group_state_strings() {
    assert(std::strcmp(group_state_to_string(GroupState::STOPPED), "STOPPED") == 0);
    assert(std::strcmp(group_state_to_string(GroupState::STARTING), "STARTING") == 0);
    assert(std::strcmp(group_state_to_string(GroupState::RUNNING), "RUNNING") == 0);
    assert(std::strcmp(group_state_to_string(GroupState::PARTIAL), "PARTIAL") == 0);
    assert(std::strcmp(group_state_to_string(GroupState::STOPPING), "STOPPING") == 0);
    assert(std::strcmp(group_state_to_string(GroupState::FAILED), "FAILED") == 0);
    std::cout << "test_group_state_strings passed" << std::endl;
}

void test_group_descriptor_defaults() {
    GroupDescriptor gd;
    assert(gd.name.empty());
    assert(gd.depends_on.empty());
    std::cout << "test_group_descriptor_defaults passed" << std::endl;
}

void test_group_runtime_info_defaults() {
    GroupRuntimeInfo gi;
    assert(gi.name.empty());
    assert(gi.state == GroupState::STOPPED);
    assert(gi.node_names.empty());
    assert(gi.healthy_count == 0);
    assert(gi.total_count == 0);
    std::cout << "test_group_runtime_info_defaults passed" << std::endl;
}

int main() {
    test_node_health_strings();
    test_orchestrator_state_strings();
    test_process_state_strings();
    test_node_descriptor_defaults();
    test_group_state_strings();
    test_group_descriptor_defaults();
    test_group_runtime_info_defaults();
    std::cout << "All types tests passed!" << std::endl;
    return 0;
}
