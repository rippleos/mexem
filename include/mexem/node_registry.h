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

    void clear();

private:
    bool dfs_cycle_detect(const std::string& node,
                          std::set<std::string>& visited,
                          std::set<std::string>& recursion_stack) const;

    std::map<std::string, NodeDescriptor> nodes_;
    mutable std::mutex mutex_;
};

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_NODE_REGISTRY_H
