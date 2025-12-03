#ifndef ANNOUNCEMENT_HPP
#define ANNOUNCEMENT_HPP

#include <string>
#include <vector>
#include <cstdint>

enum class Relationship {
    ORIGIN = 0,      // Best - where announcement started
    CUSTOMER = 1,    // From customer (makes us money)
    PEER = 2,        // From peer (neutral)
    PROVIDER = 3     // From provider (costs us money) - worst
};

struct Announcement {
    std::string prefix;
    std::vector<uint32_t> as_path;
    uint32_t next_hop_asn;
    Relationship received_from;
    bool rov_invalid;

    Announcement()
	: prefix(""),
	  as_path({}),
          next_hop_asn(0),
          received_from(Relationship::ORIGIN),
          rov_invalid(false) {}

    Announcement(const std::string& prefix, uint32_t origin_asn, bool rov_invalid = false)
        : prefix(prefix), 
          as_path({origin_asn}),
          next_hop_asn(origin_asn),
          received_from(Relationship::ORIGIN),
          rov_invalid(rov_invalid) {}
    
    Announcement(const Announcement& other) = default;
    
    bool is_better_than(const Announcement& other) const;
    Announcement create_propagated(uint32_t sender_asn, Relationship rel) const;
};

#endif
