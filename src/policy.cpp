#include "policy.hpp"


void Policy::receive(const Announcement& ann) {
    received_queue[ann.prefix].push_back(ann);
}

void Policy::process_announcements(uint32_t my_asn) {
    for (auto& [prefix, announcements] : received_queue) {
        if (announcements.empty()) continue;
        
        
        // Create candidates with prepended AS for proper length comparison
        std::vector<Announcement> candidates;
        for (const auto& ann : announcements) {
            Announcement candidate = ann;
            candidate.as_path.insert(candidate.as_path.begin(), my_asn);
            candidates.push_back(candidate);
        }
        
        // Find the best candidate
        Announcement* best = &candidates[0];
        for (size_t i = 1; i < candidates.size(); ++i) {
            if (candidates[i].is_better_than(*best)) {
                best = &candidates[i];
            }
        }
        
      
        // Compare with existing and store if better
        auto it = local_rib.find(prefix);
        if (it == local_rib.end() || best->is_better_than(it->second)) {
            local_rib[prefix] = *best;
        }
    }
}
