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
    std::cout << "test_node_descriptor_defaults passed" << std::endl;
}

int main() {
    test_node_health_strings();
    test_orchestrator_state_strings();
    test_process_state_strings();
    test_node_descriptor_defaults();
    std::cout << "All types tests passed!" << std::endl;
    return 0;
}
