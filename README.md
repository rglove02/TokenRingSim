## Token Ring Simulation
---------------------

Rylee Glover
Mar 17, 2025

*My program does not work for large number of packets (works up until around 175 packets)

# Description:
This project simulates a Token Ring network using multiple POSIX threads, shared memory, and semaphores. The goal is to model how nodes in a ring network pass a token—a special control packet—to determine which node is allowed to send data. When a node acquires the token, it checks if it has a packet ready to send; if it does, it sends the packet byte-by-byte and then passes the token to the next node. If no packet is ready, the node simply forwards the token. After the simulation finishes, the program prints out how many packets each node sent and received.

# How It Works:

Shared Memory & Structures:
I set up a shared memory region that includes a single byte for each connection between nodes, plus a dedicated structure for every node. Each node’s structure stores any pending packet that’s waiting to be sent, along with counters to keep track of packets sent and received.

Semaphores for Synchronization:
I use a set of semaphores to manage access to the shared memory and to coordinate the sending and receiving of data between nodes. This setup makes sure that the token and packet data get handled properly without any conflicts.

Semaphores used:
- EMPTY(n): Controls when a node can write data.
- FILLED(n): Signals when a node has received data.
- TO_SEND(n): Indicates when a node is ready to send a packet.
- CRIT: Ensures that access to shared memory is controlled properly.

Thread Creation:
The program creates N_NODES of threads (7 in this example), using pthread_create with each thread acting as a node in the token ring and going through token_node.

Packet Generation:
The main thread generates a given number of random packets and places them in a node’s to_send slot, where they wait for the node to grab the token.

Token Handling & Data Transmission:
Each node waits for a token—a specific byte—to appear on its incoming connection. When a node gets the token, it checks if there’s a packet waiting. If there is, the node sends the packet byte-by-byte and then passes the token along. If there isn’t a packet waiting, the node just forwards the token. If the packet is for that node, then it is processed and acknolaged.

Termination:
Once all the packets have been processed, termination is handled by setting a terminate flag in the shared memory for each node. Once the specified number of packets has been processed, the main thread locks access to the shared memory using the CRIT semaphore and sets the terminate flag to 1 for all nodes. This signals the nodes to stop processing and exit their execution loops. After setting the termination flag, the main thread releases the CRIT semaphore so that the nodes can detect the signal. When a node sees that the terminate flag is set, it completes any remaining data transmission, stops waiting for new data, and exits the thread using pthread_exit(NULL).

After signaling termination, the main thread waits for all node threads to finish by calling pthread_join() for each thread. This ensures that all threads have properly exited before proceeding to cleanup. Once all the threads have finished, the shared memory is detached using shmdt() and deallocated using shmctl(), while the semaphore set is destroyed using semctl() to free up system resources. Finally, the program prints out the total number of packets sent and received by each node before exiting. The program then prints out the final statistics, showing how many packets each node sent and received.

# Compilation and Execution:

To compile:
    make

To run:
    ./tokenRing <nPackets>
<nPackets>: the desired number of packets to simulate.
