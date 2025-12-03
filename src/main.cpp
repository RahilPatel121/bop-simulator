#include "simulator.hpp"
#include <iostream>
#include <string>

void print_usage() {
    std::cout << "Usage: bgp_simulator --relationships <file> --announcements <file> --rov-asns <file>" << std::endl;
    std::cout << "  --relationships: CAIDA AS relationships file" << std::endl;
    std::cout << "  --announcements: Announcements CSV file" << std::endl;
    std::cout << "  --rov-asns: ROV ASNs file" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string relationships_file;
    std::string announcements_file;
    std::string rov_asns_file;
    std::string output_file = "ribs.csv";
    
    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--relationships" && i + 1 < argc) {
            relationships_file = argv[++i];
        } else if (arg == "--announcements" && i + 1 < argc) {
            announcements_file = argv[++i];
        } else if (arg == "--rov-asns" && i + 1 < argc) {
            rov_asns_file = argv[++i];
        } else if (arg == "--output" && i + 1 < argc) {
            output_file = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        }
    }
    
    // Validate required arguments
    if (relationships_file.empty() || announcements_file.empty() || rov_asns_file.empty()) {
        std::cerr << "Error: Missing required arguments" << std::endl;
        print_usage();
        return 1;
    }
    
    std::cout << "=== BGP Simulator ===" << std::endl;
    
    Simulator sim;
    
    // Step 1: Load AS graph
    if (!sim.load_relationships(relationships_file)) {
        std::cerr << "Failed to load relationships" << std::endl;
        return 1;
    }
    
    // Step 2: Load ROV ASNs
    if (!sim.load_rov_asns(rov_asns_file)) {
        std::cerr << "Failed to load ROV ASNs" << std::endl;
        return 1;
    }
    
    // Step 3: Load and seed announcements
    if (!sim.load_announcements(announcements_file)) {
        std::cerr << "Failed to load announcements" << std::endl;
        return 1;
    }
    
    // Step 4: Run propagation
    sim.run_propagation();
    
    // Step 5: Export results
    if (!sim.export_ribs(output_file)) {
        std::cerr << "Failed to export RIBs" << std::endl;
        return 1;
    }
    
    std::cout << "\n✅ Simulation complete!" << std::endl;
    std::cout << "Output written to: " << output_file << std::endl;
    
    return 0;
}
