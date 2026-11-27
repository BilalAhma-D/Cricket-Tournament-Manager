# Cricket Tournament Manager (PSL Style)

CS 216L Data Structures Lab semester project (P16).

A console-based cricket tournament manager built entirely from scratch in C++17.
No STL containers or algorithms are used anywhere in this project — every data
structure below is hand-written with raw pointers and dynamic memory.

## Data structures used

- **AVL Tree** — players indexed by player ID (balanced insert/search/delete)
- **Hash Table** (separate chaining) — player lookup by name
- **Singly Linked List** — match history per team
- **Circular Queue** — round-robin fixture generation
- **Stack** — undo the last ball bowled during live scoring
- **Max-Heap** — leaderboards (top run scorers, top wicket takers)
- **Custom Quicksort** — points table sorted by net run rate (NRR)

## Features

- Create teams and add players (players get a unique ID)
- Search a player by ID (AVL tree) or by name (hash table)
- Generate a round-robin fixture list for however many teams are registered
- Play a match ball-by-ball: runs, wides, no-balls, wickets, with undo
- Points table with wins/losses/NRR, sorted with a hand-written quicksort
- Leaderboards for most runs and most wickets (max-heap)
- Per-team match history (singly linked list)
- Save/load everything to/from flat files so data survives between runs
- A dataset generator that produces 1000+ player records for stress-testing

## Build & run

```
make
./cricket_manager
```

Requires g++ with C++17 support.

## Project layout

```
include/   all headers (one data structure / class per header)
src/       all .cpp implementation files
data/      generated datasets + persisted save files
docs/      report + screenshots
```
