#include "as_graph.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <queue>
#include <algorithm>

AS* ASGraph::get_or_create_as(uint32_t asn) {
    auto it = ases.find(asn);
    if (it != ases.end()) {
        return it->second.get();
    }
    
    auto new_as = std::make_unique<AS>(asn);
    AS* as_ptr = new_as.get();
    ases[asn] = std::move(new_as);
    return as_ptr;
}

AS* ASGraph::get_as(uint32_t asn) {
    auto it = ases.find(asn);
    return (it != ases.end()) ? it->second.get() : nullptr;
}

const AS* ASGraph::get_as(uint32_t asn) const {
    auto it = ases.find(asn);
    return (it != ases.end()) ? it->second.get() : nullptr;
}

void ASGraph::add_customer_provider_relationship(uint32_t customer_asn, uint32_t provider_asn) {
    AS* customer = get_or_create_as(customer_asn);
    AS* provider = get_or_create_as(provider_asn);
    
    customer->providers.insert(provider_asn);
    provider->customers.insert(customer_asn);
}

void ASGraph::add_peer_relationship(uint32_t asn1, uint32_t asn2) {
    AS* as1 = get_or_create_as(asn1);
    AS* as2 = get_or_create_as(asn2);
    
    as1->peers.insert(asn2);
    as2->peers.insert(asn1);
}

bool ASGraph::load_caida_relationships(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filepath << std::endl;
        return false;
    }
    
    std::string line;
    int line_num = 0;
    int relationships_added = 0;
    
    while (std::getline(file, line)) {
        line_num++;
        
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        std::istringstream iss(line);
        std::string token;
        std::vector<std::string> tokens;
        
        while (std::getline(iss, token, '|')) {
            tokens.push_back(token);
        }
        
        if (tokens.size() < 3) {
            continue;
        }
        
        try {
            uint32_t as1 = std::stoul(tokens[0]);
            uint32_t as2 = std::stoul(tokens[1]);
            int relationship = std::stoi(tokens[2]);
            
            if (relationship == -1) {
                add_customer_provider_relationship(as2, as1);
                relationships_added++;
            } else if (relationship == 0) {
                add_peer_relationship(as1, as2);
                relationships_added++;
            }
            
        } catch (const std::exception& e) {
            continue;
        }
    }
    
    file.close();
    std::cout << "Loaded " << ases.size() << " ASes with " 
              << relationships_added << " relationships" << std::endl;
    return true;
}

bool ASGraph::has_cycle_dfs(uint32_t asn,
                            std::unordered_set<uint32_t>& visited,
                            std::unordered_set<uint32_t>& recursion_stack) const {
    if (recursion_stack.find(asn) != recursion_stack.end()) {
        return true;
    }
    
    if (visited.find(asn) != visited.end()) {
        return false;
    }
    
    visited.insert(asn);
    recursion_stack.insert(asn);
    
    const AS* as = get_as(asn);
    if (!as) {
        recursion_stack.erase(asn);
        return false;
    }
    
    for (uint32_t provider_asn : as->providers) {
        if (has_cycle_dfs(provider_asn, visited, recursion_stack)) {
            return true;
        }
    }
    
    recursion_stack.erase(asn);
    return false;
}

bool ASGraph::has_customer_provider_cycle() const {
    std::unordered_set<uint32_t> visited;
    std::unordered_set<uint32_t> recursion_stack;
    
    for (const auto& [asn, as] : ases) {
        if (visited.find(asn) == visited.end()) {
            if (has_cycle_dfs(asn, visited, recursion_stack)) {
                std::cerr << "Cycle detected!" << std::endl;
                return true;
            }
        }
    }
    
    return false;
}

void ASGraph::compute_propagation_ranks() {
    propagation_ranks.clear();
    for (auto& [asn, as] : ases) {
        as->propagation_rank = -1;
    }
    
    std::queue<uint32_t> to_process;
    std::unordered_map<uint32_t, int> rank_map;
    
    for (const auto& [asn, as] : ases) {
        if (as->customers.empty()) {
            as->propagation_rank = 0;
            rank_map[asn] = 0;
            to_process.push(asn);
        }
    }
    
    int max_rank = 0;
    std::unordered_map<uint32_t, std::unordered_set<uint32_t>> customers_seen;
    
    while (!to_process.empty()) {
        uint32_t current_asn = to_process.front();
        to_process.pop();
        
        const AS* current = get_as(current_asn);
        if (!current) continue;
        
        int current_rank = rank_map[current_asn];
        
        for (uint32_t provider_asn : current->providers) {
            customers_seen[provider_asn].insert(current_asn);
            
            AS* provider = get_as(provider_asn);
            if (!provider) continue;
            
            bool all_customers_ranked = true;
            for (uint32_t customer_asn : provider->customers) {
                if (customers_seen[provider_asn].find(customer_asn) == 
                    customers_seen[provider_asn].end()) {
                    all_customers_ranked = false;
                    break;
                }
            }
            
            if (all_customers_ranked) {
                int new_rank = 0;
                for (uint32_t customer_asn : provider->customers) {
                    if (rank_map.find(customer_asn) != rank_map.end()) {
                        new_rank = std::max(new_rank, rank_map[customer_asn] + 1);
                    }
                }
                
                if (rank_map.find(provider_asn) == rank_map.end() || 
                    rank_map[provider_asn] < new_rank) {
                    rank_map[provider_asn] = new_rank;
                    provider->propagation_rank = new_rank;
                    max_rank = std::max(max_rank, new_rank);
                    to_process.push(provider_asn);
                }
            }
        }
    }
    
    propagation_ranks.resize(max_rank + 1);
    
    for (const auto& [asn, as] : ases) {
        if (as->propagation_rank >= 0) {
            propagation_ranks[as->propagation_rank].push_back(asn);
        }
    }
    
    std::cout << "Flattened into " << propagation_ranks.size() << " ranks" << std::endl;
}
