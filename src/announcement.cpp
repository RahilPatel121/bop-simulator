#include "announcement.hpp"

bool Announcement::is_better_than(const Announcement& other) const {
    if (received_from != other.received_from) {
        return received_from < other.received_from;
    }
    
    if (as_path.size() != other.as_path.size()) {
        return as_path.size() < other.as_path.size();
    }
    
    return next_hop_asn < other.next_hop_asn;
}

Announcement Announcement::create_propagated(uint32_t sender_asn, 
                                             Relationship rel) const {
    Announcement new_ann(*this);
   
    new_ann.next_hop_asn = sender_asn;
    new_ann.received_from = rel;
    return new_ann;
}
