#ifndef SIMULATOR_HPP
#define SIMULATOR_HPP

#include "as_graph.hpp"
#include "announcement.hpp"
#include "bgp.hpp"
#include "rov.hpp"
#include <string>
#include <unordered_set>

class Simulator {
private:
    ASGraph graph;
    
    void propagate_up();
    void propagate_across();
    void propagate_down();
    
    Relationship get_relationship(uint32_t sender_asn, uint32_t receiver_asn);
    
public:
    Simulator() = default;
    
    bool load_relationships(const std::string& caida_file);
    bool load_rov_asns(const std::string& rov_file);
    bool load_announcements(const std::string& announcements_file);
    void run_propagation();
    bool export_ribs(const std::string& output_file);
};

#endif
