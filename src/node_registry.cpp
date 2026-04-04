#include "mexem/node_registry.h"
#include <algorithm>
#include <queue>

namespace moss {
namespace mexem {

bool NodeRegistry::register_node(const std::string& name, const NodeDescriptor& descriptor) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (nodes_.count(name)) {
        return false;
    }
    nodes_[name] = descriptor;
    nodes_[name].name = name;

    std::string group = descriptor.group.empty() ? "__default__" : descriptor.group;
    node_to_group_[name] = group;

    return true;
}

bool NodeRegistry::unregister_node(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    return nodes_.erase(name) > 0;
}

bool NodeRegistry::has_node(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return nodes_.count(name) > 0;
}

std::optional<NodeDescriptor> NodeRegistry::get_descriptor(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = nodes_.find(name);
    if (it != nodes_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::vector<std::string> NodeRegistry::get_all_node_names() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> names;
    names.reserve(nodes_.size());
    for (const auto& [name, _] : nodes_) {
        names.push_back(name);
    }
    return names;
}

size_t NodeRegistry::node_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return nodes_.size();
}

std::vector<std::string> NodeRegistry::get_dependencies(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = nodes_.find(name);
    if (it != nodes_.end()) {
        return it->second.depends_on;
    }
    return {};
}

std::vector<std::string> NodeRegistry::get_dependents(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> dependents;
    for (const auto& [node_name, desc] : nodes_) {
        for (const auto& dep : desc.depends_on) {
            if (dep == name) {
                dependents.push_back(node_name);
                break;
            }
        }
    }
    return dependents;
}

bool NodeRegistry::validate() const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [name, desc] : nodes_) {
        for (const auto& dep : desc.depends_on) {
            if (!nodes_.count(dep)) {
                return false;
            }
        }
    }
    // Validate that node groups exist
    for (const auto& [node_name, group_name] : node_to_group_) {
        if (group_name != "__default__" && !groups_.count(group_name)) {
            return false;
        }
    }
    return true;
}

bool NodeRegistry::dfs_cycle_detect(const std::string& node,
                                     std::set<std::string>& visited,
                                     std::set<std::string>& recursion_stack) const {
    visited.insert(node);
    recursion_stack.insert(node);

    auto it = nodes_.find(node);
    if (it != nodes_.end()) {
        for (const auto& dep : it->second.depends_on) {
            if (!visited.count(dep)) {
                if (dfs_cycle_detect(dep, visited, recursion_stack)) {
                    return true;
                }
            } else if (recursion_stack.count(dep)) {
                return true;
            }
        }
    }

    recursion_stack.erase(node);
    return false;
}

bool NodeRegistry::has_cycle() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::set<std::string> visited;
    std::set<std::string> recursion_stack;

    for (const auto& [name, _] : nodes_) {
        if (!visited.count(name)) {
            if (dfs_cycle_detect(name, visited, recursion_stack)) {
                return true;
            }
        }
    }
    return false;
}

std::vector<std::string> NodeRegistry::topological_sort() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::map<std::string, int> in_degree;
    for (const auto& [name, _] : nodes_) {
        in_degree[name] = 0;
    }
    for (const auto& [name, desc] : nodes_) {
        for (const auto& dep : desc.depends_on) {
            if (nodes_.count(dep)) {
                in_degree[name]++;
            }
        }
    }

    std::queue<std::string> q;
    for (const auto& [name, deg] : in_degree) {
        if (deg == 0) {
            q.push(name);
        }
    }

    std::vector<std::string> result;
    while (!q.empty()) {
        std::string current = q.front();
        q.pop();
        result.push_back(current);

        for (const auto& [name, desc] : nodes_) {
            for (const auto& dep : desc.depends_on) {
                if (dep == current) {
                    in_degree[name]--;
                    if (in_degree[name] == 0) {
                        q.push(name);
                    }
                }
            }
        }
    }

    return result;
}

void NodeRegistry::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    nodes_.clear();
    groups_.clear();
    node_to_group_.clear();
}

bool NodeRegistry::register_group(const GroupDescriptor& group) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (groups_.count(group.name)) {
        return false;
    }
    groups_[group.name] = group;
    return true;
}

bool NodeRegistry::has_group(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return groups_.count(name) > 0;
}

std::optional<GroupDescriptor> NodeRegistry::get_group_descriptor(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = groups_.find(name);
    if (it != groups_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::vector<std::string> NodeRegistry::get_all_group_names() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> names;
    names.reserve(groups_.size());
    for (const auto& [name, _] : groups_) {
        names.push_back(name);
    }
    return names;
}

size_t NodeRegistry::group_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return groups_.size();
}

std::vector<std::string> NodeRegistry::get_nodes_in_group(const std::string& group_name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> result;
    for (const auto& [node_name, g] : node_to_group_) {
        if (g == group_name) {
            result.push_back(node_name);
        }
    }
    return result;
}

std::string NodeRegistry::get_node_group(const std::string& node_name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = node_to_group_.find(node_name);
    if (it != node_to_group_.end()) {
        return it->second;
    }
    return "";
}

std::vector<std::string> NodeRegistry::group_topological_sort() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::map<std::string, int> in_degree;
    for (const auto& [name, _] : groups_) {
        in_degree[name] = 0;
    }
    for (const auto& [name, desc] : groups_) {
        for (const auto& dep : desc.depends_on) {
            if (groups_.count(dep)) {
                in_degree[name]++;
            }
        }
    }

    std::queue<std::string> q;
    for (const auto& [name, deg] : in_degree) {
        if (deg == 0) {
            q.push(name);
        }
    }

    std::vector<std::string> result;
    while (!q.empty()) {
        std::string current = q.front();
        q.pop();
        result.push_back(current);

        for (const auto& [name, desc] : groups_) {
            for (const auto& dep : desc.depends_on) {
                if (dep == current) {
                    in_degree[name]--;
                    if (in_degree[name] == 0) {
                        q.push(name);
                    }
                }
            }
        }
    }

    return result;
}

bool NodeRegistry::validate_groups() const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [name, desc] : groups_) {
        for (const auto& dep : desc.depends_on) {
            if (!groups_.count(dep)) {
                return false;
            }
        }
    }
    return true;
}

bool NodeRegistry::has_group_cycle() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::set<std::string> visited;
    std::set<std::string> recursion_stack;

    for (const auto& [name, _] : groups_) {
        if (!visited.count(name)) {
            if (dfs_group_cycle_detect(name, visited, recursion_stack)) {
                return true;
            }
        }
    }
    return false;
}

bool NodeRegistry::dfs_group_cycle_detect(const std::string& group,
                                           std::set<std::string>& visited,
                                           std::set<std::string>& recursion_stack) const {
    visited.insert(group);
    recursion_stack.insert(group);

    auto it = groups_.find(group);
    if (it != groups_.end()) {
        for (const auto& dep : it->second.depends_on) {
            if (!visited.count(dep)) {
                if (dfs_group_cycle_detect(dep, visited, recursion_stack)) {
                    return true;
                }
            } else if (recursion_stack.count(dep)) {
                return true;
            }
        }
    }

    recursion_stack.erase(group);
    return false;
}

}  // namespace mexem
}  // namespace moss
