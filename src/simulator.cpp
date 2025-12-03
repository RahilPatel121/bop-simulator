#include "simulator.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

bool Simulator::load_relationships(const std::string& caida_file) {
    std::cout << "Loading AS relationships..." << std::endl;
    
    if (!graph.load_caida_relationships(caida_file)) {
        return false;
    }
    
    if (graph.has_customer_provider_cycle()) {
        std::cerr << "Error: Cycle detected!" << std::endl;
        return false;
    }
    
    graph.compute_propagation_ranks();
    
    for (auto& [asn, as] : graph.get_all_ases()) {
        as->policy = std::make_unique<BGP>();
    }
    
    return true;
}

bool Simulator::load_rov_asns(const std::string& rov_file) {
    std::cout << "Loading ROV ASNs..." << std::endl;
    
    std::ifstream file(rov_file);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open " << rov_file << std::endl;
        return false;
    }
    
    std::string line;
    int count = 0;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        try {
            uint32_t asn = std::stoul(line);
            AS* as = graph.get_as(asn);
            
            if (as) {
                as->policy = std::make_unique<ROV>();
                count++;
            }
        } catch (const std::exception& e) {
            continue;
        }
    }
    
    file.close();
    std::cout << "Loaded " << count << " ROV ASes" << std::endl;
    return true;
}

bool Simulator::load_announcements(const std::string& announcements_file) {
    std::cout << "Loading announcements..." << std::endl;
    
    std::ifstream file(announcements_file);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open " << announcements_file << std::endl;
        return false;
    }
    
    std::string line;
    bool first_line = true;
    int count = 0;
    
    while (std::getline(file, line)) {
        if (first_line) {
            first_line = false;
            continue;
        }
        
        if (line.empty()) continue;
        
        std::istringstream iss(line);
        std::string token;
        std::vector<std::string> tokens;
        
        while (std::getline(iss, token, ',')) {
            tokens.push_back(token);
        }
        
        if (tokens.size() < 3) continue;
        
        try {
            uint32_t seed_asn = std::stoul(tokens[0]);
            std::string prefix = tokens[1]; 
            std::string rov_str = tokens[2];
	    
            bool rov_invalid = (rov_str.find("True") != std::string::npos || 
                                rov_str.find("true") != std::string::npos);
	    
            
            AS* as = graph.get_as(seed_asn);
            if (as && as->policy) {
                Announcement ann(prefix, seed_asn, rov_invalid);
                if (seed_asn == 25 && prefix == "1.2.3.0/24") {
                    std::cout << "DEBUG SEED: AS 25 seeding " << prefix 
                              << " with rov_invalid=" << rov_invalid << std::endl;
                }
                as->policy->seed_announcement(ann);
                count++;
            }
            
        } catch (const std::exception& e) {
            continue;
        }
    }
    
    file.close();
    std::cout << "Seeded " << count << " announcements" << std::endl;
    return true;
}

Relationship Simulator::get_relationship(uint32_t sender_asn, uint32_t receiver_asn) {
    AS* sender = graph.get_as(sender_asn);
    AS* receiver = graph.get_as(receiver_asn);
    
    if (!sender || !receiver) {
        return Relationship::PROVIDER;
    }
    
    if (receiver->customers.count(sender_asn) > 0) {
        return Relationship::CUSTOMER;
    }
    
    if (receiver->peers.count(sender_asn) > 0) {
        return Relationship::PEER;
    }
    
    return Relationship::PROVIDER;
}

void Simulator::propagate_up() {
    const auto& ranks = graph.get_propagation_ranks();
    
    for (size_t rank = 0; rank < ranks.size(); ++rank) {
        for (uint32_t sender_asn : ranks[rank]) {
            AS* sender = graph.get_as(sender_asn);
            if (!sender || !sender->policy) continue;
            
            const auto& local_rib = sender->policy->get_local_rib();
            
            for (const auto& [prefix, ann] : local_rib) {
                for (uint32_t provider_asn : sender->providers) {
                    AS* provider = graph.get_as(provider_asn);
                    if (!provider || !provider->policy) continue;
                    
                    Relationship rel = get_relationship(sender_asn, provider_asn);
                    Announcement propagated = ann.create_propagated(sender_asn, rel);
                    
                    provider->policy->receive(propagated);
                }
            }
        }
        
        if (rank + 1 < ranks.size()) {
            for (uint32_t asn : ranks[rank + 1]) {
                AS* as = graph.get_as(asn);
                if (as && as->policy) {
                    as->policy->process_announcements(asn);
                    as->policy->clear_received_queue();
                }
            }
        }
    }
}

void Simulator::propagate_across() {
    for (const auto& [sender_asn, sender] : graph.get_all_ases()) {
        if (!sender || !sender->policy) continue;
        
        const auto& local_rib = sender->policy->get_local_rib();
        
        for (const auto& [prefix, ann] : local_rib) {
            for (uint32_t peer_asn : sender->peers) {
                AS* peer = graph.get_as(peer_asn);
                if (!peer || !peer->policy) continue;
                
                Relationship rel = Relationship::PEER;
                Announcement propagated = ann.create_propagated(sender_asn, rel);
                
                peer->policy->receive(propagated);
            }
        }
    }
    
    for (const auto& [asn, as] : graph.get_all_ases()) {
        if (as && as->policy) {
            as->policy->process_announcements(asn);
            as->policy->clear_received_queue();
        }
    }
}

void Simulator::propagate_down() {
    const auto& ranks = graph.get_propagation_ranks();
    
    for (int rank = ranks.size() - 1; rank >= 0; --rank) {
        for (uint32_t sender_asn : ranks[rank]) {
            AS* sender = graph.get_as(sender_asn);
            if (!sender || !sender->policy) continue;
            
            const auto& local_rib = sender->policy->get_local_rib();
            
            for (const auto& [prefix, ann] : local_rib) {
                for (uint32_t customer_asn : sender->customers) {
                    AS* customer = graph.get_as(customer_asn);
                    if (!customer || !customer->policy) continue;
                    
                    Relationship rel = get_relationship(sender_asn, customer_asn);
                    Announcement propagated = ann.create_propagated(sender_asn, rel);
                    
                    customer->policy->receive(propagated);
                }
            }
        }
        
        if (rank > 0) {
            for (uint32_t asn : ranks[rank - 1]) {
                AS* as = graph.get_as(asn);
                if (as && as->policy) {
                    as->policy->process_announcements(asn);
                    as->policy->clear_received_queue();
                }
            }
        }
    }
}

void Simulator::run_propagation() {
    std::cout << "\nRunning BGP propagation..." << std::endl;
    std::cout << "  UP..." << std::endl;
    propagate_up();
    
    std::cout << "  ACROSS..." << std::endl;
    propagate_across();
    
    std::cout << "  DOWN..." << std::endl;
    propagate_down();
    
    std::cout << "Complete!" << std::endl;
}

bool Simulator::export_ribs(const std::string& output_file) {
    std::cout << "\nExporting to " << output_file << "..." << std::endl;
    
    std::ofstream file(output_file);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create " << output_file << std::endl;
        return false;
    }
    
    file << "asn,prefix,as_path" << std::endl;
        
    int count = 0;
    
    for (const auto& [asn, as] : graph.get_all_ases()) {
        if (!as || !as->policy) continue;
        
        const auto& local_rib = as->policy->get_local_rib();
        
        for (const auto& [prefix, ann] : local_rib) {
            file << asn << "," << prefix << ",\"(";
            
            
            for (size_t i = 0; i < ann.as_path.size(); ++i) {
                file << ann.as_path[i];
                if (i < ann.as_path.size() - 1) {
                    file << ", ";
                } else {
                    if (ann.as_path.size() == 1) {
                        file << ",";
                    }
                }
            }
            
            file << ")\"" << std::endl;
            count++;
        }
    }
    
    file.close();
    std::cout << "Exported " << count << " entries" << std::endl;
    return true;
}
