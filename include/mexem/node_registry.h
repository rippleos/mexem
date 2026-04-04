#ifndef MEXEM_NODE_REGISTRY_H
#define MEXEM_NODE_REGISTRY_H

#include "types.h"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <optional>

namespace moss {
namespace mexem {

class NodeRegistry {
public:
    NodeRegistry() = default;

    bool register_node(const std::string& name, const NodeDescriptor& descriptor);
    bool unregister_node(const std::string& name);
    bool has_node(const std::string& name) const;

    std::optional<NodeDescriptor> get_descriptor(const std::string& name) const;
    std::vector<std::string> get_all_node_names() const;
    size_t node_count() const;

    std::vector<std::string> get_dependencies(const std::string& name) const;
    std::vector<std::string> get_dependents(const std::string& name) const;

    bool validate() const;
    bool has_cycle() const;
    std::vector<std::string> topological_sort() const;

    // Group management
    bool register_group(const GroupDescriptor& group);
    bool has_group(const std::string& name) const;
    std::optional<GroupDescriptor> get_group_descriptor(const std::string& name) const;
    std::vector<std::string> get_all_group_names() const;
    size_t group_count() const;

    std::vector<std::string> get_nodes_in_group(const std::string& group_name) const;
    std::string get_node_group(const std::string& node_name) const;

    std::vector<std::string> group_topological_sort() const;
    bool validate_groups() const;
    bool has_group_cycle() const;

    void clear();

private:
    bool dfs_cycle_detect(const std::string& node,
                          std::set<std::string>& visited,
                          std::set<std::string>& recursion_stack) const;
    bool dfs_group_cycle_detect(const std::string& group,
                                std::set<std::string>& visited,
                                std::set<std::string>& recursion_stack) const;

    std::map<std::string, NodeDescriptor> nodes_;
    std::map<std::string, GroupDescriptor> groups_;
    std::map<std::string, std::string> node_to_group_;
    mutable std::mutex mutex_;
};

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_NODE_REGISTRY_H
