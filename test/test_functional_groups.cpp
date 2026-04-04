#include "mexem/orchestrator.h"
#include "mexem/types.h"
#include <iostream>
#include <cassert>
#include <algorithm>
#include <vector>
#include <string>

using namespace moss::mexem;

static NodeDescriptor make_node(const std::string& name,
                                 const std::string& group,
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
    desc.group = group;
    return desc;
}

void test_registry_group_register_and_query() {
    NodeRegistry reg;

    GroupDescriptor g1;
    g1.name = "sensing";
    assert(reg.register_group(g1));
    assert(!reg.register_group(g1));  // duplicate
    assert(reg.has_group("sensing"));
    assert(!reg.has_group("perception"));
    assert(reg.group_count() == 1);

    auto desc = reg.get_group_descriptor("sensing");
    assert(desc.has_value());
    assert(desc->name == "sensing");

    auto names = reg.get_all_group_names();
    assert(names.size() == 1);
    assert(names[0] == "sensing");

    std::cout << "test_registry_group_register_and_query passed" << std::endl;
}

void test_registry_node_to_group_mapping() {
    NodeRegistry reg;

    GroupDescriptor g1;
    g1.name = "sensing";
    reg.register_group(g1);

    GroupDescriptor g2;
    g2.name = "planning";
    reg.register_group(g2);

    NodeDescriptor n1 = make_node("camera", "sensing", {}, 1);
    NodeDescriptor n2 = make_node("lidar", "sensing", {}, 2);
    NodeDescriptor n3 = make_node("planner", "planning", {}, 3);

    reg.register_node("camera", n1);
    reg.register_node("lidar", n2);
    reg.register_node("planner", n3);

    auto sensing_nodes = reg.get_nodes_in_group("sensing");
    assert(sensing_nodes.size() == 2);

    auto planning_nodes = reg.get_nodes_in_group("planning");
    assert(planning_nodes.size() == 1);
    assert(planning_nodes[0] == "planner");

    assert(reg.get_node_group("camera") == "sensing");
    assert(reg.get_node_group("planner") == "planning");
    assert(reg.get_node_group("nonexistent").empty());

    std::cout << "test_registry_node_to_group_mapping passed" << std::endl;
}

void test_registry_default_group() {
    NodeRegistry reg;

    NodeDescriptor n1;
    n1.name = "solo";
    n1.executable = "/bin/echo";
    // group is empty, should map to __default__
    reg.register_node("solo", n1);

    assert(reg.get_node_group("solo") == "__default__");
    auto nodes = reg.get_nodes_in_group("__default__");
    assert(nodes.size() == 1);
    assert(nodes[0] == "solo");

    std::cout << "test_registry_default_group passed" << std::endl;
}

void test_registry_group_topological_sort() {
    NodeRegistry reg;

    GroupDescriptor g1;
    g1.name = "sensing";
    reg.register_group(g1);

    GroupDescriptor g2;
    g2.name = "perception";
    g2.depends_on = {"sensing"};
    reg.register_group(g2);

    GroupDescriptor g3;
    g3.name = "planning";
    g3.depends_on = {"perception"};
    reg.register_group(g3);

    auto order = reg.group_topological_sort();
    assert(order.size() == 3);

    std::map<std::string, int> pos;
    for (int i = 0; i < static_cast<int>(order.size()); i++) {
        pos[order[i]] = i;
    }
    assert(pos["sensing"] < pos["perception"]);
    assert(pos["perception"] < pos["planning"]);

    std::cout << "test_registry_group_topological_sort passed" << std::endl;
}

void test_registry_group_cycle_detection() {
    NodeRegistry reg;

    GroupDescriptor g1;
    g1.name = "a";
    g1.depends_on = {"b"};
    reg.register_group(g1);

    GroupDescriptor g2;
    g2.name = "b";
    g2.depends_on = {"a"};
    reg.register_group(g2);

    assert(reg.has_group_cycle());

    NodeRegistry reg2;
    GroupDescriptor g3;
    g3.name = "x";
    reg2.register_group(g3);

    GroupDescriptor g4;
    g4.name = "y";
    g4.depends_on = {"x"};
    reg2.register_group(g4);

    assert(!reg2.has_group_cycle());

    std::cout << "test_registry_group_cycle_detection passed" << std::endl;
}

void test_registry_validate_groups() {
    NodeRegistry reg;

    GroupDescriptor g1;
    g1.name = "sensing";
    reg.register_group(g1);

    GroupDescriptor g2;
    g2.name = "planning";
    g2.depends_on = {"sensing"};
    reg.register_group(g2);

    assert(reg.validate_groups());

    GroupDescriptor g3;
    g3.name = "bad";
    g3.depends_on = {"nonexistent"};
    reg.register_group(g3);

    assert(!reg.validate_groups());

    std::cout << "test_registry_validate_groups passed" << std::endl;
}

void test_orchestrator_load_with_groups() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "group_test";
    config.domain_id = "1";

    GroupDescriptor sensing;
    sensing.name = "sensing";
    config.groups.push_back(sensing);

    GroupDescriptor perception;
    perception.name = "perception";
    perception.depends_on = {"sensing"};
    config.groups.push_back(perception);

    config.nodes.push_back(make_node("camera", "sensing", {}, 1));
    config.nodes.push_back(make_node("lidar", "sensing", {}, 2));
    config.nodes.push_back(make_node("detector", "perception", {"camera"}, 3));

    assert(orch->load_system_config(config));
    assert(orch->registry().group_count() == 2);
    assert(orch->registry().has_group("sensing"));
    assert(orch->registry().has_group("perception"));

    auto group_order = orch->get_group_startup_order();
    assert(group_order.size() == 2);
    assert(group_order[0] == "sensing");
    assert(group_order[1] == "perception");

    std::cout << "test_orchestrator_load_with_groups passed" << std::endl;
}

void test_orchestrator_load_without_groups_backward_compat() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "legacy";
    config.domain_id = "0";

    // No groups defined, nodes have no group field
    config.nodes.push_back(make_node("A", "", {}, 1));
    config.nodes.push_back(make_node("B", "", {"A"}, 2));

    assert(orch->load_system_config(config));
    // All nodes should be in __default__ group
    assert(orch->registry().has_group("__default__"));
    auto nodes = orch->registry().get_nodes_in_group("__default__");
    assert(nodes.size() == 2);

    std::cout << "test_orchestrator_load_without_groups_backward_compat passed" << std::endl;
}

void test_orchestrator_implicit_group_deps() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "implicit";
    config.domain_id = "0";

    // No explicit groups, but nodes have group fields
    // camera in sensing, detector depends on camera (cross-group)
    config.nodes.push_back(make_node("camera", "sensing", {}, 1));
    config.nodes.push_back(make_node("detector", "perception", {"camera"}, 2));

    assert(orch->load_system_config(config));
    assert(orch->registry().group_count() == 2);

    auto group_order = orch->get_group_startup_order();
    assert(group_order.size() == 2);
    // sensing should come before perception (implicit dep)
    std::map<std::string, int> pos;
    for (int i = 0; i < static_cast<int>(group_order.size()); i++) {
        pos[group_order[i]] = i;
    }
    assert(pos["sensing"] < pos["perception"]);

    std::cout << "test_orchestrator_implicit_group_deps passed" << std::endl;
}

void test_orchestrator_group_info() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "info_test";
    config.domain_id = "0";

    GroupDescriptor g1;
    g1.name = "drivers";
    config.groups.push_back(g1);

    config.nodes.push_back(make_node("cam", "drivers", {}, 1));
    config.nodes.push_back(make_node("lidar", "drivers", {}, 2));

    orch->load_system_config(config);

    auto gi = orch->get_group_info("drivers");
    assert(gi.name == "drivers");
    assert(gi.state == GroupState::STOPPED);
    assert(gi.total_count == 2);
    assert(gi.healthy_count == 0);

    auto all = orch->get_all_group_info();
    assert(all.size() == 1);
    assert(all[0].name == "drivers");

    std::cout << "test_orchestrator_group_info passed" << std::endl;
}

void test_orchestrator_group_info_nonexistent() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.nodes.push_back(make_node("A", "", {}, 1));
    orch->load_system_config(config);

    auto gi = orch->get_group_info("nonexistent");
    assert(gi.name == "nonexistent");
    assert(gi.total_count == 0);

    std::cout << "test_orchestrator_group_info_nonexistent passed" << std::endl;
}

void test_orchestrator_start_stop_group_no_deps() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "start_stop_test";
    config.domain_id = "0";

    GroupDescriptor g1;
    g1.name = "solo";
    config.groups.push_back(g1);

    config.nodes.push_back(make_node("node1", "solo", {}, 1));

    orch->load_system_config(config);

    // start_group requires actual process launch, so this tests the path
    // when orchestrator is not yet started
    bool started = orch->start_group("solo");
    // May fail since /bin/echo exits immediately, but should not crash
    (void)started;

    orch->stop_group("solo");

    std::cout << "test_orchestrator_start_stop_group_no_deps passed" << std::endl;
}

void test_orchestrator_group_dep_not_running() {
    auto orch = Orchestrator::create();
    SystemConfig config;
    config.system_name = "dep_test";
    config.domain_id = "0";

    GroupDescriptor g1;
    g1.name = "base";
    config.groups.push_back(g1);

    GroupDescriptor g2;
    g2.name = "upper";
    g2.depends_on = {"base"};
    config.groups.push_back(g2);

    config.nodes.push_back(make_node("base_node", "base", {}, 1));
    config.nodes.push_back(make_node("upper_node", "upper", {}, 2));

    orch->load_system_config(config);

    // Starting "upper" without "base" running should fail
    bool result = orch->start_group("upper");
    assert(!result);

    std::cout << "test_orchestrator_group_dep_not_running passed" << std::endl;
}

int main() {
    test_registry_group_register_and_query();
    test_registry_node_to_group_mapping();
    test_registry_default_group();
    test_registry_group_topological_sort();
    test_registry_group_cycle_detection();
    test_registry_validate_groups();
    test_orchestrator_load_with_groups();
    test_orchestrator_load_without_groups_backward_compat();
    test_orchestrator_implicit_group_deps();
    test_orchestrator_group_info();
    test_orchestrator_group_info_nonexistent();
    test_orchestrator_start_stop_group_no_deps();
    test_orchestrator_group_dep_not_running();

    std::cout << "All functional groups tests passed!" << std::endl;
    return 0;
}
