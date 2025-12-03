Rahil Patel
CSE 3150
2025

This is a BGP program that simulates routing announcements across the internet.

How to compile this:

g++ -std=c++17 -Wall -O3 \
    src/as_graph.cpp \
    src/announcement.cpp \
    src/policy.cpp \
    src/rov.cpp \
    src/simulator.cpp \
    src/main.cpp \
    -o bgp_simulator

How to run:

./bgp_simulator \
  --relationships <relationship_file> \
  --announcements <announcements.csv> \
  --rov-asns <rov_asns.csv> \
  --output <output.csv>


Test Results:

All of thest tests passed with 100% accuracy. I did a prefix test, subprefix test, and cycle detection test.

How it works:

The program reads a file that describes which ISPs connect to each other. There is a peer-to-peer connection, 
and a custojmer-provider connection. 

I used hashmaps because it allowed for fast lookups when checking relationships between ISPs. 

I also decided to store 3 seperate sets per AS, (customers, peers, and providers). This made it easier to check if
the AS is correct, without searching.

For detecting cycles, before running the simulation, it checks if there are any loops in the customer-provider
relationships, which would be invalid. It uses depth-first search to find these cycles. This is important for the program because if AS A, is the customer of AS B, and AS B, is a customer of AS A, thats not possible. The program would exit with a error code 1, or a non-zero if this were to happen.


The program ranks Ases as well, and it assigns each As as a rank based off amount of customers. 0, is a small Ases, no cusotmers, and a larger one is a big provider. It helps determine the order of processing announcements. 

The announcements spread in three phases, UP, ACROSS, and DOWN. For UP, its customers to providers, for ACROSS, its peers to peers, and for DOWN, its providers to customers. This order helps prevent invalid routing loops.

The program chooses the best route by following a couple rules, checking the relationship, the shorter path if its the same, and lower ASN if its the same. This comparison happens after adding the current AS to the path. I had a issue with this while testing, I compared before adding, and it gave incorrect results.

Building AS Paths:

The AS path shows how to get from one point to the destination. Each AS adds itself to the front of the path.

Biggest challenges: 

The AS-path building, and figuring out when to prepend the AS number.

Relationship checking, had to check from recievers perspective, not the senders, I had it backwards at first. 

There was a bug with the CSv parsing as well, the rov_invalid had "True, insstead of just True. 


Output: 

Expected output 


Exporting to ribs.csv...
Exported 78022 entries

✅ Simulation complete!
Output written to: ribs.csv
Comparing files (sorted, ignoring whitespace):
  Expected: /Users/rahilpatel/Downloads/bench-3/prefix/ribs.csv
  Actual:   ribs.csv

✓ Files match perfectly!
=== BGP Simulator ===
Loading AS relationships...
Loaded 3 ASes with 3 relationships
Cycle detected!
Error: Cycle detected!
Failed to load relationships
Exit code: 1


That is what it should be. It took around 35-50 seconds to run through and print outputs everytime I tested it.
