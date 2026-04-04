#ifndef MEXEM_STATUS_MONITOR_H
#define MEXEM_STATUS_MONITOR_H

#include "types.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>

namespace moss {
namespace mexem {

using HealthChangeCallback = std::function<void(const std::string& name, NodeHealth old_health, NodeHealth new_health)>;

class StatusMonitor {
public:
    StatusMonitor();
    ~StatusMonitor();

    bool init(const std::vector<NodeDescriptor>& nodes);
    void start();
    void stop();

    NodeHealth get_health(const std::string& name) const;
    std::map<std::string, NodeHealth> get_all_health() const;

    void set_health_change_callback(HealthChangeCallback callback);

    bool is_running() const { return running_.load(); }

private:
    void poll_loop();

    std::map<std::string, uint32_t> node_ids_;
    std::map<std::string, NodeHealth> health_map_;
    mutable std::mutex mutex_;

    HealthChangeCallback health_callback_;
    std::thread poll_thread_;
    std::atomic<bool> running_{false};
    bool initialized_{false};
};

}  // namespace mexem
}  // namespace moss

#endif  // MEXEM_STATUS_MONITOR_H
