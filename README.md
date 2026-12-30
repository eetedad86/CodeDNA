# CodeDNA — Similarity Analysis of Source Code Files

A Data Structures & Algorithms project implementing a from-scratch tool in C++17 to compare source-code files, rank similar pairs, group related files, and find optimal chains between files.

All core data structures and algorithms are implemented from scratch without using STL containers (`vector`, `map`, `set`, `queue`, `stack`, `sort`, `heap`, etc.).

## Features

- **Custom Data Structures** (`structures.hpp`)
  - `Array<T>`: fixed-size array with automatic memory management
  - `HashMap`: separate chaining with a custom string hash function
  - `HashSet`: built on top of `HashMap`
  - `Queue`: singly linked-list queue
  - `MaxHeap`: custom binary max-heap with deterministic tie-breaking
- **K-Gram & Jaccard Similarity** (`similarity.hpp`)
  - Splits files into words (case-sensitive) using a circular 3-word window (`K = 3`)
  - Stores unique K-grams per file in a `HashSet`
  - Computes Jaccard similarity: `|A ∩ B| / |A ∪ B|`
- **Dynamic Programming on Lines** (`similarity.hpp`)
  - **LCS** (Longest Common Subsequence) similarity
  - **Edit Distance** similarity (insert, delete, replace on lines)
  - Reuses a single contiguous DP table for both algorithms
- **Graph Analysis** (`graph.hpp`)
  - Adjacency matrix representation with threshold `70%`
  - **DFS** for connected components (file groups)
  - **BFS** for shortest path (`path` command)
- **Ranking**
  - All pairs ranked from highest to lowest Jaccard similarity using `MaxHeap`
- **Bonus: Widest Path** (`widest` command)
  - Modified max-min Dijkstra on the complete graph to maximize the weakest link (bottleneck) along a chain of files

## Project Structure

```text
.
├── main.cpp          # CLI, corpus loading, command handling
├── similarity.hpp    # Text/Document, K-Gram, Jaccard, LCS, Edit Distance
├── graph.hpp         # Graph, DFS, BFS, Widest Path
└── structures.hpp    # Array, HashMap, HashSet, Queue, MaxHeap
