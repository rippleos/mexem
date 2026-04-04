#ifndef MEXEM_CLI_H
#define MEXEM_CLI_H

#include "orchestrator.h"
#include <string>
#include <vector>
#include <memory>

namespace moss {
namespace mexem {

struct CliOptions {
    std::string command;
    std::string config_path;
    std::string node_name;
    bool no_cascade = false;
    bool force = false;
    int timeout_sec = 30;
    bool json_output = false;
    bool watch = false;
};

class CLI {
public:
    CLI() = default;

    int run(int argc, char* argv[]);

private:
    CliOptions parse_args(int argc, char* argv[]) const;
    void print_usage() const;

    int cmd_start(const CliOptions& opts);
    int cmd_stop(const CliOptions& opts);
    int cmd_status(const CliOptions& opts);
    int cmd_topo(const CliOptions& opts);
    int cmd_check(const CliOptions& opts);
    int cmd_start_node(const CliOptions& opts);
    int cmd_stop_node(const CliOptions& opts);
    int cmd_restart_node(const CliOptions& opts);
    int cmd_info(const CliOptions& opts);
    int cmd_groups(const CliOptions& opts);
    int cmd_group_info(const CliOptions& opts);
    int cmd_start_group(const CliOptions& opts);
    int cmd_stop_group(const CliOptions& opts);
    int cmd_restart_group(const CliOptions& opts);

    void print_status_table(const std::vector<NodeRuntimeInfo>& infos) const;
    void print_status_json(const std::vector<NodeRuntimeInfo>& infos) const;
    void watch_status(const CliOptions& opts) const;

    std::shared_ptr<Orchestrator> orchestrator_;
};

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_CLI_H
