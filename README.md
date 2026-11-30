# Robot Evolution Simulator

A C++ genetic algorithm simulation where autonomous agents evolve movement policies to forage for batteries and maximize survival across a grid environment. Built from scratch under strict systems constraints—**no STL containers (`std::vector`) and no smart pointers**—featuring manual heap lifecycle management and a custom $O(d \cdot n)$ radix sort.

## How It Works

### Environment & Mechanics
* **Grid:** A `10x10` bounded arena surrounded by perimeter walls (`1`), empty tiles (`0`), and randomly distributed batteries (`2`) covering 40% of the map.
* **Energy Economy:** Each robot starts with `5` energy, spends `1` energy per move, and gains `+5` energy upon collecting a battery. Simulation ends for a robot when its energy hits `0`.
* **Sensors:** On every turn, the robot reads its four cardinal neighbors (North, East, South, West) encoded as a 4-digit base-3 integer (e.g., `1020` = Wall North, Empty East, Battery South, Empty West).

### Genetic Encoding & Evolution
* **Genome:** Each robot carries `16` unique `(sensor_code, direction)` genes. On each turn, it scans its genome for a matching sensor code and executes the corresponding move (`North`, `East`, `South`, `West`). If no exact match exists, the 16th gene acts as a fallback default action.
* **Selection & Reproduction:**
  1. All `100` robots run until energy depletion.
  2. The population is ranked by turns survived using an in-place **Least-Significant-Digit (LSD) Radix Sort**.
  3. The bottom 50% of the population is replaced by offspring bred from adjacent pairs of the top 50% (1st + 2nd, 3rd + 4th, etc.) via single-point midpoint crossover (`8` genes from each parent) and a `5%` per-gene mutation rate.

## Performance Progression

Across `10,000` generations (`100` robots per generation), average survival typically climbs from ~15 moves in Generation 1 to ~80+ moves as wall-avoidance and battery-seeking genes propagate:

```text
| Generation      1 | Average Lifetime:    17 | Longest Lifetime:     50 |
| Generation   2000 | Average Lifetime:    32 | Longest Lifetime:    100 |
| Generation   4000 | Average Lifetime:    38 | Longest Lifetime:     90 |
| Generation   6000 | Average Lifetime:    62 | Longest Lifetime:    135 |
| Generation   8000 | Average Lifetime:    73 | Longest Lifetime:    170 |
| Generation  10000 | Average Lifetime:    68 | Longest Lifetime:    180 |

Longest lifetime achieved: 200 in generation 8047.
Highest average lifetime achieved: 92 in generation 7576.
```

## Build & Run
Compile with any C++11 (or newer) compiler:

```Bash
g++ -std=c++17 -O3 -Wall -Wextra robot_evolution.cpp -o robot_evolution
./robot_evolution
```

## Configuration
* Simulation parameters can be tuned via the top-level constants in robot_evolution.cpp:
* TRIALS — Number of generations to simulate (default: 10000)
* ROBOT_COUNT — Population size per generation (default: 100)
* MUTATION_RATE — Percentage chance of random gene mutation during crossover (default: 5)
* PLAY_BEST_ROBOT — Set to true to print a step-by-step ASCII replay of the final generation's top performer

## Design Constraints & Implementation Notes
* Zero STL Containers / Smart Pointers: Population arrays and radix sort buffers use raw pointers (Robot**) with explicit allocation and cleanup across generational turnovers.
* Custom Radix Sort: Ranks robot lifetimes in $O(d \cdot n)$ time without comparison-based STL sorting utilities.