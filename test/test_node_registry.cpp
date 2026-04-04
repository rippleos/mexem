#include "mexem/node_registry.h"
#include <iostream>
#include <cassert>
#include <map>

using namespace moss::mexem;

void test_register_and_query() {
    NodeRegistry reg;

    NodeDescriptor a;
    a.name = "node_a";
    a.executable = "/bin/echo";

    NodeDescriptor b;
    b.name = "node_b";
    b.executable = "/bin/echo";
    b.depends_on = {"node_a"};

    assert(reg.register_node("node_a", a));
    assert(reg.register_node("node_b", b));
    assert(!reg.register_node("node_a", a));  // duplicate
    assert(reg.has_node("node_a"));
    assert(reg.has_node("node_b"));
    assert(!reg.has_node("node_c"));
    assert(reg.node_count() == 2);

    auto desc = reg.get_descriptor("node_b");
    assert(desc.has_value());
    assert(desc->depends_on.size() == 1);
    assert(desc->depends_on[0] == "node_a");

    assert(!reg.get_descriptor("nonexistent").has_value());

    auto names = reg.get_all_node_names();
    assert(names.size() == 2);

    std::cout << "test_register_and_query passed" << std::endl;
}

void test_dependencies() {
    NodeRegistry reg;

    NodeDescriptor a;
    a.name = "node_a";
    a.executable = "/bin/echo";

    NodeDescriptor b;
    b.name = "node_b";
    b.executable = "/bin/echo";
    b.depends_on = {"node_a"};

    NodeDescriptor c;
    c.name = "node_c";
    c.executable = "/bin/echo";
    c.depends_on = {"node_a", "node_b"};

    reg.register_node("node_a", a);
    reg.register_node("node_b", b);
    reg.register_node("node_c", c);

    auto deps_c = reg.get_dependencies("node_c");
    assert(deps_c.size() == 2);

    auto deps_a = reg.get_dependencies("node_a");
    assert(deps_a.empty());

    auto dependents_a = reg.get_dependents("node_a");
    assert(dependents_a.size() == 2);

    auto dependents_c = reg.get_dependents("node_c");
    assert(dependents_c.empty());

    std::cout << "test_dependencies passed" << std::endl;
}

void test_validate() {
    NodeRegistry reg;

    NodeDescriptor a;
    a.name = "node_a";
    a.executable = "/bin/echo";

    NodeDescriptor b;
    b.name = "node_b";
    b.executable = "/bin/echo";
    b.depends_on = {"node_a"};

    NodeDescriptor c;
    c.name = "node_c";
    c.executable = "/bin/echo";
    c.depends_on = {"missing_node"};

    reg.register_node("node_a", a);
    reg.register_node("node_b", b);
    assert(reg.validate());

    reg.register_node("node_c", c);
    assert(!reg.validate());

    std::cout << "test_validate passed" << std::endl;
}

void test_cycle_detection() {
    NodeRegistry reg;

    NodeDescriptor a;
    a.name = "node_a";
    a.executable = "/bin/echo";
    a.depends_on = {"node_c"};

    NodeDescriptor b;
    b.name = "node_b";
    b.executable = "/bin/echo";
    b.depends_on = {"node_a"};

    NodeDescriptor c;
    c.name = "node_c";
    c.executable = "/bin/echo";
    c.depends_on = {"node_b"};

    reg.register_node("node_a", a);
    reg.register_node("node_b", b);
    reg.register_node("node_c", c);
    assert(reg.has_cycle());

    NodeRegistry reg2;
    NodeDescriptor x;
    x.name = "node_x";
    x.executable = "/bin/echo";

    NodeDescriptor y;
    y.name = "node_y";
    y.executable = "/bin/echo";
    y.depends_on = {"node_x"};

    reg2.register_node("node_x", x);
    reg2.register_node("node_y", y);
    assert(!reg2.has_cycle());

    std::cout << "test_cycle_detection passed" << std::endl;
}

void test_topological_sort() {
    NodeRegistry reg;

    NodeDescriptor sensor;
    sensor.name = "sensor";
    sensor.executable = "/bin/echo";

    NodeDescriptor can;
    can.name = "can";
    can.executable = "/bin/echo";

    NodeDescriptor perception;
    perception.name = "perception";
    perception.executable = "/bin/echo";
    perception.depends_on = {"sensor"};

    NodeDescriptor localization;
    localization.name = "localization";
    localization.executable = "/bin/echo";
    localization.depends_on = {"sensor", "can"};

    NodeDescriptor planning;
    planning.name = "planning";
    planning.executable = "/bin/echo";
    planning.depends_on = {"perception", "localization"};

    NodeDescriptor control;
    control.name = "control";
    control.executable = "/bin/echo";
    control.depends_on = {"planning", "can"};

    reg.register_node("sensor", sensor);
    reg.register_node("can", can);
    reg.register_node("perception", perception);
    reg.register_node("localization", localization);
    reg.register_node("planning", planning);
    reg.register_node("control", control);

    auto order = reg.topological_sort();
    assert(order.size() == 6);

    // Verify ordering constraints
    std::map<std::string, int> pos;
    for (int i = 0; i < static_cast<int>(order.size()); i++) {
        pos[order[i]] = i;
    }

    assert(pos["sensor"] < pos["perception"]);
    assert(pos["sensor"] < pos["localization"]);
    assert(pos["can"] < pos["localization"]);
    assert(pos["can"] < pos["control"]);
    assert(pos["perception"] < pos["planning"]);
    assert(pos["localization"] < pos["planning"]);
    assert(pos["planning"] < pos["control"]);

    std::cout << "test_topological_sort passed" << std::endl;
}

void test_unregister() {
    NodeRegistry reg;

    NodeDescriptor a;
    a.name = "node_a";
    a.executable = "/bin/echo";

    reg.register_node("node_a", a);
    assert(reg.has_node("node_a"));
    assert(reg.unregister_node("node_a"));
    assert(!reg.has_node("node_a"));
    assert(!reg.unregister_node("node_a"));

    std::cout << "test_unregister passed" << std::endl;
}

int main() {
    test_register_and_query();
    test_dependencies();
    test_validate();
    test_cycle_detection();
    test_topological_sort();
    test_unregister();
    std::cout << "All node_registry tests passed!" << std::endl;
    return 0;
}
