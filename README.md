# Network Simulation Project

A computer networking simulation project developed using **OMNeT++** to model communication between multiple network clients, a router, DNS server, and a TFTP-style file server.

## Overview

This project simulates a small network environment where multiple clients communicate with servers through a router. It demonstrates basic network communication, IP addressing, DNS lookup, file upload/download operations, data chunking, configurable network delays, and network performance statistics.

The network topology is defined using **NED**, while the network components and their behavior are implemented in **C++**.

## Network Architecture

The simulated network contains:

* Multiple network clients
* A router
* A DNS server
* A TFTP-style network server
* Ethernet communication channels

The default configuration uses three clients connected to the router. The router provides connectivity between the clients, DNS server, and network server.

```text
                    +----------------+
                    |   DNS Server   |
                    | 192.168.1.20   |
                    +--------+-------+
                             |
                             |
+-------------+       +------+-------+       +----------------+
|   Client 0  |-------|              |-------| TFTP Server   |
| 192.168.1.10|       |    Router    |       | 192.168.1.100 |
+-------------+       | 192.168.1.1  |       +----------------+
                      |              |
+-------------+-------|              |
|   Client 1  |       +------+-------+
| 192.168.1.11|              |
+-------------+              |
                             |
+-------------+--------------+
|   Client 2  |
| 192.168.1.12|
+-------------+
```

## Main Components

### Network Clients

The `NetworkClient` module represents client devices in the simulated network.

Each client can be configured with:

* IP address
* Router IP
* DNS server IP
* Server hostname
* Filename
* File size
* Upload/download mode
* Request delay
* Data chunk size

### Router

The `Router` module provides connectivity between the clients, DNS server, and network server.

Default router IP:

```text
192.168.1.1
```

### DNS Server

The DNS server handles hostname lookup requests.

Default configuration:

```text
IP Address: 192.168.1.20
Lookup Delay: 0.05 seconds
```

### Network Server

The network server provides file transfer functionality and supports configurable:

* IP address
* Data chunk size
* Processing delay
* Encryption option

Default server IP:

```text
192.168.1.100
```

## Network Configuration

The simulated Ethernet channel is configured with:

* Data rate: **100 Mbps**
* Propagation delay: **0.5 ms**

These parameters are defined in the NED network topology.

## File Transfer

The simulation supports both **upload and download** operations.

The default three-client configuration demonstrates different traffic patterns:

| Client   | IP Address   | Operation | File               |
| -------- | ------------ | --------- | ------------------ |
| Client 0 | 192.168.1.10 | Download  | `readme.txt`       |
| Client 1 | 192.168.1.11 | Upload    | `uploaded_doc.pdf` |
| Client 2 | 192.168.1.12 | Download  | `data.csv`         |

File data is transferred using configurable chunks, with the default chunk size set to **512 bytes**.

## Encryption

The network server configuration includes an encryption option, which is enabled by default in the simulation configuration.

The project contains a dedicated encryption module implemented in C++.

## Simulation Configuration

The main simulation configuration is defined in:

```text
src/omnetpp.ini
```

The simulation uses:

```text
network = CompleteNetwork
sim-time-limit = 120s
```

The project also records scalar and vector simulation results for analysis.

## Project Structure

```text
Network_Final_project/
│
├── simulations/
│   ├── omnetpp.ini
│   ├── package.ned
│   └── run
│
├── src/
│   ├── CompleteNetwork.ned
│   ├── omnetpp.ini
│   ├── FileTransferMsg.msg
│   │
│   └── Modules/
│       ├── dns_server.cc
│       ├── encryption.cc
│       ├── encryption.h
│       ├── network_client.cc
│       ├── network_server.cc
│       └── router.cc
│
├── out/
├── Makefile
└── project configuration files
```

## Technologies Used

* **OMNeT++**
* **NED**
* **C++**
* Network Simulation
* Ethernet Networking
* DNS
* Router Simulation
* File Transfer
* IP Addressing
* Network Performance Statistics

## Learning Outcomes

Through this project, the following networking concepts were explored and implemented in a simulated environment:

* Network topology design
* Client-server communication
* Router-based communication
* IP addressing
* DNS lookup
* File upload and download
* Data chunking
* Network delay and data-rate configuration
* Network simulation and performance statistics
* Basic network security through an encryption component

## Purpose

The project was developed as an academic networking project to gain practical experience in designing and simulating a network environment and understanding how different network components communicate with each other.


