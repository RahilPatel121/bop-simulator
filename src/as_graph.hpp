#ifndef AS_GRAPH_HPP
#define AS_GRAPH_HPP

#include <cstdint>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <string>
#include <memory>
#include "policy.hpp"

class AS {
public:
    uint32_t asn;
    std::unordered_set<uint32_t> providers;
    std::unordered_set<uint32_t> customers;
    std::unordered_set<uint32_t> peers;
    int propagation_rank;
    std::unique_ptr<Policy> policy;
    
    explicit AS(uint32_t asn) 
        : asn(asn), propagation_rank(-1) {}
};

class ASGraph {
private:
    std::unordered_map<uint32_t, std::unique_ptr<AS>> ases;
    std::vector<std::vector<uint32_t>> propagation_ranks;
    
    bool has_cycle_dfs(uint32_t asn, 
                       std::unordered_set<uint32_t>& visited,
                       std::unordered_set<uint32_t>& recursion_stack) const;

public:
    ASGraph() = default;
    
    AS* get_or_create_as(uint32_t asn);
    AS* get_as(uint32_t asn);
    const AS* get_as(uint32_t asn) const;
    
    void add_customer_provider_relationship(uint32_t customer_asn, uint32_t provider_asn);
    void add_peer_relationship(uint32_t asn1, uint32_t asn2);
    
    bool load_caida_relationships(const std::string& filepath);
    bool has_customer_provider_cycle() const;
    void compute_propagation_ranks();
    
    size_t num_ases() const { return ases.size(); }
    const std::vector<std::vector<uint32_t>>& get_propagation_ranks() const { 
        return propagation_ranks; 
    }
    const std::unordered_map<uint32_t, std::unique_ptr<AS>>& get_all_ases() const {
        return ases;
    }
};

#endif
