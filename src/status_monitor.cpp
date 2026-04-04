#include "mexem/status_monitor.h"

extern "C" {
#include <msafety/safety_monitor.h>
#include <msafety/types.h>
}

#include <chrono>
#include <thread>

namespace moss {
namespace mexem {

StatusMonitor::StatusMonitor() = default;

StatusMonitor::~StatusMonitor() {
    stop();
}

bool StatusMonitor::init(const std::vector<NodeDescriptor>& nodes) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (initialized_) {
        return false;
    }

    if (msafety_monitor_init() != MSAFETY_OK) {
        return false;
    }

    for (const auto& node : nodes) {
        node_ids_[node.name] = node.node_id;
        health_map_[node.name] = NodeHealth::UNKNOWN;
        msafety_monitor_add_node(node.node_id);
    }

    initialized_ = true;
    return true;
}

void StatusMonitor::start() {
    if (running_.load() || !initialized_) {
        return;
    }

    running_.store(true);
    poll_thread_ = std::thread(&StatusMonitor::poll_loop, this);
}

void StatusMonitor::stop() {
    if (!running_.load()) {
        return;
    }

    running_.store(false);
    if (poll_thread_.joinable()) {
        poll_thread_.join();
    }

    if (initialized_) {
        msafety_monitor_cleanup();
        initialized_ = false;
    }
}

NodeHealth StatusMonitor::get_health(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = health_map_.find(name);
    if (it != health_map_.end()) {
        return it->second;
    }
    return NodeHealth::UNKNOWN;
}

std::map<std::string, NodeHealth> StatusMonitor::get_all_health() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return health_map_;
}

void StatusMonitor::set_health_change_callback(HealthChangeCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    health_callback_ = std::move(callback);
}

void StatusMonitor::poll_loop() {
    while (running_.load()) {
        std::map<std::string, NodeHealth> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            snapshot = health_map_;
        }

        for (auto& [name, health] : snapshot) {
            auto id_it = node_ids_.find(name);
            if (id_it == node_ids_.end()) {
                continue;
            }

            msafety_health_report_t report{};
            int ret = msafety_monitor_get_health(id_it->second, &report);

            NodeHealth new_health = NodeHealth::UNKNOWN;
            if (ret == MSAFETY_OK) {
                if (report.is_alive) {
                    switch (report.status) {
                        case MSAFETY_STATUS_HEALTHY:
                            new_health = NodeHealth::HEALTHY;
                            break;
                        case MSAFETY_STATUS_DEGRADED:
                            new_health = NodeHealth::DEGRADED;
                            break;
                        case MSAFETY_STATUS_FAULT:
                            new_health = NodeHealth::FAULT;
                            break;
                        default:
                            new_health = NodeHealth::UNKNOWN;
                            break;
                    }
                } else {
                    new_health = NodeHealth::FAULT;
                }
            }

            NodeHealth old_health;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                old_health = health_map_[name];
                health_map_[name] = new_health;
            }

            if (old_health != new_health && health_callback_) {
                health_callback_(name, old_health, new_health);
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

}  // namespace mexem
}  // namespace moss
