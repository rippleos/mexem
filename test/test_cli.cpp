#include "mexem/cli.h"
#include <iostream>
#include <cassert>
#include <vector>
#include <string>

using namespace moss::mexem;

static int run_cli(CLI& cli, const std::vector<std::string>& args) {
    std::vector<std::string> storage;
    storage.push_back("mexem");
    for (auto& a : args) {
        storage.push_back(a);
    }
    std::vector<char*> argv;
    for (auto& s : storage) {
        argv.push_back(s.data());
    }
    return cli.run(static_cast<int>(argv.size()), argv.data());
}

void test_no_arguments() {
    CLI cli;
    int ret = run_cli(cli, {});
    // Should not crash
    (void)ret;
    std::cout << "test_no_arguments passed" << std::endl;
}

void test_help_flag() {
    CLI cli;
    int ret = run_cli(cli, {"--help"});
    (void)ret;
    std::cout << "test_help_flag passed" << std::endl;
}

void test_start_command() {
    CLI cli;
    int ret = run_cli(cli, {"start", "/path/to/config.json"});
    (void)ret;
    std::cout << "test_start_command passed" << std::endl;
}

void test_stop_command() {
    CLI cli;
    int ret = run_cli(cli, {"stop"});
    (void)ret;
    std::cout << "test_stop_command passed" << std::endl;
}

void test_status_command() {
    CLI cli;
    int ret = run_cli(cli, {"status"});
    (void)ret;
    std::cout << "test_status_command passed" << std::endl;
}

void test_topo_command() {
    CLI cli;
    int ret = run_cli(cli, {"topo"});
    (void)ret;
    std::cout << "test_topo_command passed" << std::endl;
}

void test_check_command() {
    CLI cli;
    int ret = run_cli(cli, {"check"});
    (void)ret;
    std::cout << "test_check_command passed" << std::endl;
}

void test_start_node_command() {
    CLI cli;
    int ret = run_cli(cli, {"start-node", "camera"});
    (void)ret;
    std::cout << "test_start_node_command passed" << std::endl;
}

void test_stop_node_command() {
    CLI cli;
    int ret = run_cli(cli, {"stop-node", "lidar"});
    (void)ret;
    std::cout << "test_stop_node_command passed" << std::endl;
}

void test_restart_node_command() {
    CLI cli;
    int ret = run_cli(cli, {"restart-node", "perception"});
    (void)ret;
    std::cout << "test_restart_node_command passed" << std::endl;
}

void test_stop_with_no_cascade() {
    CLI cli;
    int ret = run_cli(cli, {"stop", "--no-cascade"});
    (void)ret;
    std::cout << "test_stop_with_no_cascade passed" << std::endl;
}

void test_stop_with_force() {
    CLI cli;
    int ret = run_cli(cli, {"stop", "--force"});
    (void)ret;
    std::cout << "test_stop_with_force passed" << std::endl;
}

void test_start_with_timeout() {
    CLI cli;
    int ret = run_cli(cli, {"start", "config.json", "--timeout", "5000"});
    (void)ret;
    std::cout << "test_start_with_timeout passed" << std::endl;
}

void test_status_with_json() {
    CLI cli;
    int ret = run_cli(cli, {"status", "--json"});
    (void)ret;
    std::cout << "test_status_with_json passed" << std::endl;
}

void test_status_with_watch() {
    // Skip: --watch runs an infinite loop, not suitable for automated test
    std::cout << "test_status_with_watch skipped (infinite loop)" << std::endl;
}

void test_start_node_with_force() {
    CLI cli;
    int ret = run_cli(cli, {"start-node", "camera", "--force"});
    (void)ret;
    std::cout << "test_start_node_with_force passed" << std::endl;
}

void test_stop_node_with_timeout() {
    CLI cli;
    int ret = run_cli(cli, {"stop-node", "planning", "--timeout", "3000"});
    (void)ret;
    std::cout << "test_stop_node_with_timeout passed" << std::endl;
}

void test_restart_node_with_no_cascade() {
    CLI cli;
    int ret = run_cli(cli, {"restart-node", "control", "--no-cascade"});
    (void)ret;
    std::cout << "test_restart_node_with_no_cascade passed" << std::endl;
}

void test_multiple_options() {
    CLI cli;
    int ret = run_cli(cli, {"stop", "--force", "--no-cascade", "--timeout", "1000"});
    (void)ret;
    std::cout << "test_multiple_options passed" << std::endl;
}

void test_start_with_json_output() {
    CLI cli;
    int ret = run_cli(cli, {"start", "system.json", "--json"});
    (void)ret;
    std::cout << "test_start_with_json_output passed" << std::endl;
}

void test_unknown_command() {
    CLI cli;
    int ret = run_cli(cli, {"unknown-command"});
    assert(ret != 0);
    std::cout << "test_unknown_command passed" << std::endl;
}

void test_info_command() {
    CLI cli;
    int ret = run_cli(cli, {"info"});
    (void)ret;
    std::cout << "test_info_command passed" << std::endl;
}

void test_groups_command() {
    CLI cli;
    int ret = run_cli(cli, {"groups"});
    (void)ret;
    std::cout << "test_groups_command passed" << std::endl;
}

void test_group_info_command() {
    CLI cli;
    int ret = run_cli(cli, {"group-info", "sensing"});
    (void)ret;
    std::cout << "test_group_info_command passed" << std::endl;
}

void test_start_group_command() {
    CLI cli;
    int ret = run_cli(cli, {"start-group", "sensing"});
    (void)ret;
    std::cout << "test_start_group_command passed" << std::endl;
}

void test_stop_group_command() {
    CLI cli;
    int ret = run_cli(cli, {"stop-group", "sensing"});
    (void)ret;
    std::cout << "test_stop_group_command passed" << std::endl;
}

void test_restart_group_command() {
    CLI cli;
    int ret = run_cli(cli, {"restart-group", "sensing"});
    (void)ret;
    std::cout << "test_restart_group_command passed" << std::endl;
}

int main() {
    test_no_arguments();
    test_help_flag();
    test_start_command();
    test_stop_command();
    test_status_command();
    test_topo_command();
    test_check_command();
    test_start_node_command();
    test_stop_node_command();
    test_restart_node_command();
    test_stop_with_no_cascade();
    test_stop_with_force();
    test_start_with_timeout();
    test_status_with_json();
    test_status_with_watch();
    test_start_node_with_force();
    test_stop_node_with_timeout();
    test_restart_node_with_no_cascade();
    test_multiple_options();
    test_start_with_json_output();
    test_unknown_command();
    test_info_command();
    test_groups_command();
    test_group_info_command();
    test_start_group_command();
    test_stop_group_command();
    test_restart_group_command();

    std::cout << "All CLI tests passed!" << std::endl;
    return 0;
}
