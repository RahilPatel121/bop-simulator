#ifndef POLICY_HPP
#define POLICY_HPP

#include "announcement.hpp"
#include <unordered_map>
#include <vector>
#include <string>

class Policy {
protected:
    std::unordered_map<std::string, Announcement> local_rib;
    std::unordered_map<std::string, std::vector<Announcement>> received_queue;
    
public:
    virtual ~Policy() = default;
    
    virtual void receive(const Announcement& ann);
    virtual void process_announcements(uint32_t my_asn);
    
    const std::unordered_map<std::string, Announcement>& get_local_rib() const {
        return local_rib;
    }
    
    void clear_received_queue() {
        received_queue.clear();
    }
    
    void seed_announcement(const Announcement& ann) {
        local_rib[ann.prefix] = ann;
    }
};

#endif
