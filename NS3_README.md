# NS-3 Setup & Run Guide — Assignment 2, Q1
## ECE/CSE 538 Wireless Networks

---

## Installation (Linux / macOS / WSL)

> **Windows users**: Run `wsl --install` in PowerShell (Admin), restart,
> then open Ubuntu terminal and follow the steps below.

```bash
# 1. Download NS-3.42
wget https://www.nsnam.org/releases/ns-allinone-3.42.tar.bz2
tar xfj ns-allinone-3.42.tar.bz2
cd ns-allinone-3.42/ns-3.42

# 2. Configure and build
./ns3 configure --enable-examples --enable-tests
./ns3 build

# 3. Verify installation
./test.py
./ns3 run scratch/scratch-simulator.cc
# Should print: "Scratch simulator"
```

---

## Copying Simulation Files

```bash
# Create the Q1 subfolder inside scratch/
mkdir -p scratch/Q1

# Copy all provided files into scratch/Q1/
cp /path/to/Q1_part_a.cc  scratch/Q1/
cp /path/to/Q1_part_b.cc  scratch/Q1/
cp /path/to/Q1_part_c.cc  scratch/Q1/
cp /path/to/Q1_part_d.cc  scratch/Q1/
cp /path/to/Q1_part_e.cc  scratch/Q1/
cp /path/to/CMakeLists.txt scratch/Q1/

# Rebuild after adding new files
./ns3 build
```

---

## Running Each Part

```bash
# From ns-allinone-3.42/ns-3.42/

# Part (a) — Topology verification (default N=3 clients)
./ns3 run scratch/Q1/Q1_part_a

# Part (b) — TCP upload throughput & completion time
./ns3 run scratch/Q1/Q1_part_b
# Optional: change number of clients
./ns3 run "scratch/Q1/Q1_part_b --N=4"

# Part (c) — Upload + UDP background
./ns3 run scratch/Q1/Q1_part_c

# Part (d) — Path loss + fading + AARF + varying distances
./ns3 run scratch/Q1/Q1_part_d

# Part (e) — RTS/CTS, both packet sizes
./ns3 run scratch/Q1/Q1_part_e

# Part (e) — Only small packets (500B)
./ns3 run "scratch/Q1/Q1_part_e --pktSize=500"

# Part (e) — Only large packets (1500B)
./ns3 run "scratch/Q1/Q1_part_e --pktSize=1500"
```

---

## Plotting Results

CSV output files are written to the **ns-3.42/** root directory.

```bash
# Install matplotlib if needed
pip3 install matplotlib numpy

# Plot all parts
python3 /path/to/plot_results.py --part all

# Plot individual parts
python3 /path/to/plot_results.py --part b
python3 /path/to/plot_results.py --part c
python3 /path/to/plot_results.py --part d
python3 /path/to/plot_results.py --part e
```

Output PNG files: `plot_part_b.png`, `plot_part_c.png`, `plot_part_d.png`, `plot_part_e.png`

---

## Output Files Summary

| Part | Output CSV files |
|------|-----------------|
| (b)  | throughput_b.csv, completion_b.csv |
| (c)  | throughput_c.csv, completion_c.csv |
| (d)  | throughput_d.csv, completion_d.csv |
| (e)  | results_e_500.csv, results_e_1500.csv |

---

## Topology Overview

```
[STA_1] [STA_2] ... [STA_N]
      \      |      /
       \     |     /    802.11g WiFi (10.1.1.0/24)
        [   AP   ]
            |
        P2P link: 500 Mbps, 50 ms delay
        (192.168.1.0/24)
            |
        [ Server ]
```

- WiFi network: 10.1.1.0/24 (STAs: .2, .3, ...; AP: .1)
- P2P network: 192.168.1.0/24 (AP: .1, Server: .2)
- TCP uploads: clients → server (BulkSendApplication)
- UDP background: server → clients (OnOffApplication, 500 Kbps)
- Parts (d)/(e): clients placed at 5m, 25m, 50m from AP
