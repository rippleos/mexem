#include "mexem/status_monitor.h"
#include "mexem/types.h"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>
#include <atomic>
#include <vector>
#include <string>

extern "C" {
#include "msafety/heartbeat_agent.h"
#include "msafety/safety_monitor.h"
#include "msafety/types.h"
}

using namespace moss::mexem;

static NodeDescriptor make_node(const std::string& name, uint32_t id) {
    NodeDescriptor desc;
    desc.name = name;
    desc.executable = "/bin/echo";
    desc.node_id = id;
    return desc;
}

static void cleanup_msafety() {
    msafety_agent_stop();
    msafety_monitor_cleanup();
}

void test_init_empty_list() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes;
    assert(mon.init(nodes));
    mon.stop();
    cleanup_msafety();
    std::cout << "test_init_empty_list passed" << std::endl;
}

void test_init_single_node() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("camera", 1001) };
    assert(mon.init(nodes));
    mon.stop();
    cleanup_msafety();
    std::cout << "test_init_single_node passed" << std::endl;
}

void test_init_multiple_nodes() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = {
        make_node("sensor", 1001),
        make_node("perception", 1002),
        make_node("planning", 1003)
    };
    assert(mon.init(nodes));
    mon.stop();
    cleanup_msafety();
    std::cout << "test_init_multiple_nodes passed" << std::endl;
}

void test_start_after_init() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("node_a", 3001) };
    mon.init(nodes);
    mon.start();
    assert(mon.is_running());
    mon.stop();
    assert(!mon.is_running());
    cleanup_msafety();
    std::cout << "test_start_after_init passed" << std::endl;
}

void test_stop_without_start() {
    cleanup_msafety();
    StatusMonitor mon;
    mon.stop();
    assert(!mon.is_running());
    cleanup_msafety();
    std::cout << "test_stop_without_start passed" << std::endl;
}

void test_start_stop_multiple_times() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("node_a", 3003) };
    mon.init(nodes);

    for (int i = 0; i < 3; ++i) {
        mon.start();
        assert(mon.is_running());
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        mon.stop();
        assert(!mon.is_running());
    }
    cleanup_msafety();
    std::cout << "test_start_stop_multiple_times passed" << std::endl;
}

void test_get_health_registered_node() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("healthy_node", 4001) };
    mon.init(nodes);
    mon.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    auto health = mon.get_health("healthy_node");
    // Without agent, should be UNKNOWN or FAULT
    assert(health == NodeHealth::UNKNOWN || health == NodeHealth::FAULT);

    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_health_registered_node passed" << std::endl;
}

void test_get_health_unregistered_node() {
    cleanup_msafety();
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("real_node", 4002) };
    mon.init(nodes);
    mon.start();

    auto health = mon.get_health("phantom_node");
    assert(health == NodeHealth::UNKNOWN);

    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_health_unregistered_node passed" << std::endl;
}

void test_get_health_healthy_status() {
    cleanup_msafety();
    uint32_t node_id = 5001;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("alive_node", node_id) };
    mon.init(nodes);
    mon.start();

    int ret = msafety_agent_init(node_id);
    assert(ret == MSAFETY_OK);
    msafety_agent_report_status(MSAFETY_STATUS_HEALTHY);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto health = mon.get_health("alive_node");
    assert(health == NodeHealth::HEALTHY);

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_health_healthy_status passed" << std::endl;
}

void test_get_health_degraded_status() {
    cleanup_msafety();
    uint32_t node_id = 5002;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("degraded_node", node_id) };
    mon.init(nodes);
    mon.start();

    msafety_agent_init(node_id);
    msafety_agent_report_status(MSAFETY_STATUS_DEGRADED);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto health = mon.get_health("degraded_node");
    assert(health == NodeHealth::DEGRADED);

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_health_degraded_status passed" << std::endl;
}

void test_get_health_fault_status() {
    cleanup_msafety();
    uint32_t node_id = 5003;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("faulty_node", node_id) };
    mon.init(nodes);
    mon.start();

    msafety_agent_init(node_id);
    msafety_agent_report_status(MSAFETY_STATUS_FAULT);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto health = mon.get_health("faulty_node");
    assert(health == NodeHealth::FAULT);

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_health_fault_status passed" << std::endl;
}

void test_get_all_health_empty() {
    cleanup_msafety();
    StatusMonitor mon;
    mon.start();
    auto all = mon.get_all_health();
    assert(all.empty());
    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_all_health_empty passed" << std::endl;
}

void test_get_all_health_multiple_nodes() {
    cleanup_msafety();
    uint32_t id1 = 6001;
    uint32_t id2 = 6002;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = {
        make_node("node1", id1),
        make_node("node2", id2)
    };
    mon.init(nodes);
    mon.start();

    msafety_agent_init(id1);
    msafety_agent_report_status(MSAFETY_STATUS_HEALTHY);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto all = mon.get_all_health();
    assert(all.size() == 2);

    auto it1 = all.find("node1");
    assert(it1 != all.end());
    assert(it1->second == NodeHealth::HEALTHY);

    auto it2 = all.find("node2");
    assert(it2 != all.end());
    assert(it2->second == NodeHealth::UNKNOWN || it2->second == NodeHealth::FAULT);

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_get_all_health_multiple_nodes passed" << std::endl;
}

void test_health_change_callback_fires() {
    cleanup_msafety();
    uint32_t node_id = 7001;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("callback_node", node_id) };

    std::atomic<int> callback_count{0};
    std::string callback_node_name;
    NodeHealth callback_new_health = NodeHealth::UNKNOWN;

    mon.set_health_change_callback(
        [&](const std::string& name, NodeHealth, NodeHealth new_h) {
            callback_count++;
            callback_node_name = name;
            callback_new_health = new_h;
        }
    );

    mon.init(nodes);
    mon.start();

    msafety_agent_init(node_id);
    msafety_agent_report_status(MSAFETY_STATUS_HEALTHY);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    assert(callback_count.load() >= 1);
    if (callback_count.load() > 0) {
        assert(callback_node_name == "callback_node");
        assert(callback_new_health == NodeHealth::HEALTHY);
    }

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_health_change_callback_fires passed" << std::endl;
}

void test_health_transition_healthy_to_fault() {
    cleanup_msafety();
    uint32_t node_id = 8001;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("transition_node", node_id) };

    std::atomic<int> callback_count{0};
    mon.set_health_change_callback(
        [&](const std::string&, NodeHealth, NodeHealth) {
            callback_count++;
        }
    );

    mon.init(nodes);
    mon.start();

    msafety_agent_init(node_id);
    msafety_agent_report_status(MSAFETY_STATUS_HEALTHY);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto h1 = mon.get_health("transition_node");
    assert(h1 == NodeHealth::HEALTHY);

    msafety_agent_report_status(MSAFETY_STATUS_FAULT);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    auto h2 = mon.get_health("transition_node");
    assert(h2 == NodeHealth::FAULT);

    assert(callback_count.load() >= 2);

    msafety_agent_stop();
    mon.stop();
    cleanup_msafety();
    std::cout << "test_health_transition_healthy_to_fault passed" << std::endl;
}

void test_heartbeat_timeout_detection() {
    cleanup_msafety();
    uint32_t node_id = 8002;
    StatusMonitor mon;
    std::vector<NodeDescriptor> nodes = { make_node("timeout_node", node_id) };

    mon.init(nodes);
    mon.start();

    msafety_agent_init(node_id);
    msafety_agent_report_status(MSAFETY_STATUS_HEALTHY);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    auto h1 = mon.get_health("timeout_node");
    assert(h1 == NodeHealth::HEALTHY);

    // Stop agent and wait for timeout
    msafety_agent_stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(800));

    auto h2 = mon.get_health("timeout_node");
    assert(h2 == NodeHealth::FAULT || h2 == NodeHealth::UNKNOWN);

    mon.stop();
    cleanup_msafety();
    std::cout << "test_heartbeat_timeout_detection passed" << std::endl;
}

void test_is_running_initially_false() {
    StatusMonitor mon;
    assert(!mon.is_running());
    std::cout << "test_is_running_initially_false passed" << std::endl;
}

int main() {
    test_init_empty_list();
    test_init_single_node();
    test_init_multiple_nodes();
    test_start_after_init();
    test_stop_without_start();
    test_start_stop_multiple_times();
    test_get_health_registered_node();
    test_get_health_unregistered_node();
    test_get_health_healthy_status();
    test_get_health_degraded_status();
    test_get_health_fault_status();
    test_get_all_health_empty();
    test_get_all_health_multiple_nodes();
    test_health_change_callback_fires();
    test_health_transition_healthy_to_fault();
    test_heartbeat_timeout_detection();
    test_is_running_initially_false();

    std::cout << "All status_monitor tests passed!" << std::endl;
    return 0;
}
