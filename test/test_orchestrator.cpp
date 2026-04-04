#include "mexem/orchestrator.h"
#include "mexem/types.h"
#include <iostream>
#include <cassert>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <vector>
#include <string>

using namespace moss::mexem;

static std::string g_test_dir;

static NodeDescriptor make_node(const std::string& name,
                                 const std::vector<std::string>& deps = {},
                                 uint32_t id = 0) {
    NodeDescriptor desc;
    desc.name = name;
    desc.executable = "/bin/echo";
    desc.arguments = {name};
    desc.depends_on = deps;
    desc.node_id = id;
    desc.respawn = false;
    desc.required = true;
    return desc;
}

static void write_file(const std::string& path, const std::string& content) {
    std::ofstream ofs(path);
    ofs << content;
    ofs.close();
}

static void setup_configs() {
    g_test_dir = std::filesystem::temp_directory_path().string() + "/mexem_orch_test";
    std::filesystem::create_directories(g_test_dir);

    write_file(g_test_dir + "/valid.json", R"({
        "system_name": "test_system",
        "domain_id": "1",
        "nodes": [
            {
                "name": "sensor",
                "executable": "/bin/echo",
                "arguments": ["sensor"],
                "depends_on": [],
                "respawn": false,
                "required": true,
                "node_id": 1
            },
            {
                "name": "perception",
                "executable": "/bin/echo",
                "arguments": ["perception"],
                "depends_on": ["sensor"],
                "respawn": true,
                "respawn_delay_ms": 500,
                "respawn_max_attempts": 3,
                "required": true,
                "node_id": 2
            },
            {
                "name": "planning",
                "executable": "/bin/echo",
                "arguments": ["planning"],
                "depends_on": ["perception"],
                "respawn": false,
                "required": true,
                "node_id": 3
            }
        ]
    })");

    write_file(g_test_dir + "/invalid.json", "{ bad json ][}");

    write_file(g_test_dir + "/empty_nodes.json", R"({
        "system_name": "empty_system",
        "domain_id": "0",
        "nodes": []
    })");

    write_file(g_test_dir + "/cycle.json", R"({
        "system_name": "cycle_system",
        "domain_id": "0",
        "nodes": [
            {
                "name": "a",
                "executable": "/bin/echo",
                "depends_on": ["b"],
                "node_id": 1
            },
            {
                "name": "b",
                "executable": "/bin/echo",
                "depends_on": ["a"],
                "node_id": 2
            }
        ]
    })");

    write_file(g_test_dir + "/invalid_dep.json", R"({
        "system_name": "bad_deps",
        "domain_id": "0",
        "nodes": [
            {
                "name": "lonely",
                "executable": "/bin/echo",
                "depends_on": ["ghost_node"],
                "node_id": 1
            }
        ]
    })");
}

static void cleanup_configs() {
    std::filesystem::remove_all(g_test_dir);
}

void test_create_not_null() {
    auto orch = Orchestrator::create();
    assert(orch != nullptr);
    std::cout << "test_create_not_null passed" << std::endl;
}

void test_initial_state_is_idle() {
    auto orch = Orchestrator::create();
    assert(orch->get_state() == OrchestratorState::IDLE);
    std::cout << "test_initial_state_is_idle passed" << std::endl;
}

void test_load_system_config_direct() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "direct_test";
    config.domain_id = "42";
    config.nodes.push_back(make_node("node_a", {}, 1));
    config.nodes.push_back(make_node("node_b", {"node_a"}, 2));

    assert(orch->load_system_config(config));
    assert(orch->get_state() == OrchestratorState::IDLE);
    std::cout << "test_load_system_config_direct passed" << std::endl;
}

void test_load_system_config_empty() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "empty";
    config.domain_id = "0";

    assert(orch->load_system_config(config));
    std::cout << "test_load_system_config_empty passed" << std::endl;
}

void test_load_config_file_valid() {
    auto orch = Orchestrator::create();
    std::string path = g_test_dir + "/valid.json";
    assert(orch->load_system_config(path));

    auto order = orch->get_startup_order();
    assert(order.size() == 3);
    assert(order[0] == "sensor");
    assert(order[1] == "perception");
    assert(order[2] == "planning");
    std::cout << "test_load_config_file_valid passed" << std::endl;
}

void test_load_config_file_invalid() {
    auto orch = Orchestrator::create();
    std::string path = g_test_dir + "/invalid.json";
    assert(!orch->load_system_config(path));
    std::cout << "test_load_config_file_invalid passed" << std::endl;
}

void test_load_config_file_nonexistent() {
    auto orch = Orchestrator::create();
    assert(!orch->load_system_config("/nonexistent/path/config.json"));
    std::cout << "test_load_config_file_nonexistent passed" << std::endl;
}

void test_load_config_file_empty_nodes() {
    auto orch = Orchestrator::create();
    std::string path = g_test_dir + "/empty_nodes.json";
    assert(orch->load_system_config(path));
    auto order = orch->get_startup_order();
    assert(order.empty());
    std::cout << "test_load_config_file_empty_nodes passed" << std::endl;
}

void test_validate_dependencies_valid() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    config.nodes.push_back(make_node("B", {"A"}, 2));
    config.nodes.push_back(make_node("C", {"A", "B"}, 3));

    orch->load_system_config(config);
    assert(orch->validate_dependencies());
    std::cout << "test_validate_dependencies_valid passed" << std::endl;
}

void test_validate_dependencies_invalid_ref() {
    auto orch = Orchestrator::create();
    std::string path = g_test_dir + "/invalid_dep.json";
    orch->load_system_config(path);
    assert(!orch->validate_dependencies());
    std::cout << "test_validate_dependencies_invalid_ref passed" << std::endl;
}

void test_validate_dependencies_cycle() {
    auto orch = Orchestrator::create();
    std::string path = g_test_dir + "/cycle.json";
    orch->load_system_config(path);
    assert(!orch->validate_dependencies());
    std::cout << "test_validate_dependencies_cycle passed" << std::endl;
}

void test_startup_order_before_config() {
    auto orch = Orchestrator::create();
    auto order = orch->get_startup_order();
    assert(order.empty());
    std::cout << "test_startup_order_before_config passed" << std::endl;
}

void test_startup_order_linear() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    config.nodes.push_back(make_node("B", {"A"}, 2));
    config.nodes.push_back(make_node("C", {"B"}, 3));

    orch->load_system_config(config);
    auto order = orch->get_startup_order();

    assert(order.size() == 3);
    auto pos_a = std::find(order.begin(), order.end(), "A") - order.begin();
    auto pos_b = std::find(order.begin(), order.end(), "B") - order.begin();
    auto pos_c = std::find(order.begin(), order.end(), "C") - order.begin();
    assert(pos_a < pos_b);
    assert(pos_b < pos_c);
    std::cout << "test_startup_order_linear passed" << std::endl;
}

void test_startup_order_diamond() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    config.nodes.push_back(make_node("B", {"A"}, 2));
    config.nodes.push_back(make_node("C", {"A"}, 3));
    config.nodes.push_back(make_node("D", {"B", "C"}, 4));

    orch->load_system_config(config);
    auto order = orch->get_startup_order();

    assert(order.size() == 4);
    std::map<std::string, int> pos;
    for (int i = 0; i < static_cast<int>(order.size()); i++) {
        pos[order[i]] = i;
    }
    assert(pos["A"] < pos["B"]);
    assert(pos["A"] < pos["C"]);
    assert(pos["B"] < pos["D"]);
    assert(pos["C"] < pos["D"]);
    std::cout << "test_startup_order_diamond passed" << std::endl;
}

void test_startup_order_parallel() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("X", {}, 1));
    config.nodes.push_back(make_node("Y", {}, 2));
    config.nodes.push_back(make_node("Z", {}, 3));

    orch->load_system_config(config);
    auto order = orch->get_startup_order();
    assert(order.size() == 3);
    std::cout << "test_startup_order_parallel passed" << std::endl;
}

void test_node_info_nonexistent() {
    auto orch = Orchestrator::create();
    auto info = orch->get_node_info("nonexistent");
    assert(info.name.empty());
    std::cout << "test_node_info_nonexistent passed" << std::endl;
}

void test_node_info_after_config() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("test_node", {}, 1));
    orch->load_system_config(config);

    auto info = orch->get_node_info("test_node");
    assert(info.name == "test_node");
    assert(info.health == NodeHealth::UNKNOWN);
    std::cout << "test_node_info_after_config passed" << std::endl;
}

void test_all_node_info_empty() {
    auto orch = Orchestrator::create();
    auto all_info = orch->get_all_node_info();
    assert(all_info.empty());
    std::cout << "test_all_node_info_empty passed" << std::endl;
}

void test_all_node_info_after_config() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    config.nodes.push_back(make_node("B", {"A"}, 2));
    orch->load_system_config(config);

    auto all_info = orch->get_all_node_info();
    assert(all_info.size() == 2);
    std::cout << "test_all_node_info_after_config passed" << std::endl;
}

void test_start_node_without_config() {
    auto orch = Orchestrator::create();
    bool result = orch->start_node("phantom");
    assert(!result);
    std::cout << "test_start_node_without_config passed" << std::endl;
}

void test_stop_node_without_config() {
    auto orch = Orchestrator::create();
    bool result = orch->stop_node("phantom");
    assert(!result);
    std::cout << "test_stop_node_without_config passed" << std::endl;
}

void test_start_node_nonexistent() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    orch->load_system_config(config);

    bool result = orch->start_node("nonexistent");
    assert(!result);
    std::cout << "test_start_node_nonexistent passed" << std::endl;
}

void test_restart_nonexistent_node() {
    auto orch = Orchestrator::create();
    bool result = orch->restart_node("phantom");
    assert(!result);
    std::cout << "test_restart_nonexistent_node passed" << std::endl;
}

void test_registry_access() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", {}, 1));
    config.nodes.push_back(make_node("B", {"A"}, 2));
    orch->load_system_config(config);

    const auto& reg = orch->registry();
    assert(reg.has_node("A"));
    assert(reg.has_node("B"));
    assert(reg.node_count() == 2);
    std::cout << "test_registry_access passed" << std::endl;
}

int main() {
    setup_configs();

    test_create_not_null();
    test_initial_state_is_idle();
    test_load_system_config_direct();
    test_load_system_config_empty();
    test_load_config_file_valid();
    test_load_config_file_invalid();
    test_load_config_file_nonexistent();
    test_load_config_file_empty_nodes();
    test_validate_dependencies_valid();
    test_validate_dependencies_invalid_ref();
    test_validate_dependencies_cycle();
    test_startup_order_before_config();
    test_startup_order_linear();
    test_startup_order_diamond();
    test_startup_order_parallel();
    test_node_info_nonexistent();
    test_node_info_after_config();
    test_all_node_info_empty();
    test_all_node_info_after_config();
    test_start_node_without_config();
    test_stop_node_without_config();
    test_start_node_nonexistent();
    test_restart_nonexistent_node();
    test_registry_access();

    cleanup_configs();

    std::cout << "All orchestrator tests passed!" << std::endl;
    return 0;
}
