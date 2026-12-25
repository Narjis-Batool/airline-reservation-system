<div align="center">

# Airline Reservation System

**Flight scheduling, route search and passenger booking, powered by core data structures**

![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![HTML5](https://img.shields.io/badge/Web_Demo-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![Course](https://img.shields.io/badge/EE222-DSA_Project-2ea44f?style=for-the-badge)

</div>

---

## Table of Contents
- [Overview](#overview)
- [Features](#features)
- [Data Structures and Algorithms](#data-structures-and-algorithms)
- [Getting Started](#getting-started)
- [Project Files](#project-files)
- [Limitations and Future Work](#limitations-and-future-work)
- [Team](#team)

## Overview
A menu-driven C++ console application that manages flight schedules and passenger reservations across six cities in Pakistan: Lahore, Karachi, Islamabad, Peshawar, Quetta and Multan. It was built as the EE222 (Data Structures and Algorithms) term project at GIK Institute.

## Features
- View serviced cities, departures, arrivals and all flights
- Find every city reachable from an origin
- Find the path with the least total flight time
- Search direct or one-stop routes (30-minute minimum layover)
- Make one-way or round-trip bookings
- View and cancel reservations
- List the passengers on any flight

## Data Structures and Algorithms
| Component | Purpose | Time Complexity |
|---|---|---|
| Hash table (linear probing) | City lookup | O(1) average |
| Sorted array + binary search | Flight lookup | O(log E) |
| Sorted linked list | Reservation insertion | O(R) |
| Depth-first search | Reachable cities | O(V + E) |
| Dijkstra's algorithm | Shortest path | O(V² + E) |

*V = cities, E = flights, R = reservations*

## Getting Started
**Requirement:** a C++ compiler such as g++.

```bash
g++ airline_reservation_system.cpp -o airline
./airline
```

On Windows, run `airline.exe`. City and passenger names are single words and case-sensitive.

**Web demo:** download `air_pak_airline_reservation_system_Frontend.html` and open it in a browser. It is a standalone JavaScript version with its own sample data.

## Project Files
| File | Description |
|---|---|
| `airline_reservation_system.cpp` | C++ source code |
| `air_pak_airline_reservation_system_Frontend` | Web demo |
| `Airline_Reservation_System_Report.pdf` | Project report |
| `Airline_Reservation_System_ppt.pptx` | Presentation slides |

## Limitations and Future Work
Data is held in memory only, and route search allows at most one connection. Possible additions include persistent storage, fares and seat capacity, and multi-stop routing.

## Team
- Narjis Batool
- Rameen Ali Syed
- Urooj Waseem Khan
- Unzila Hanif
