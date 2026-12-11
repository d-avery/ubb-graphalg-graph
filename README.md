# Graph

A C++ `Graph` class that loads a graph from a text file and provides traversals, connectivity and cycle checks, minimum spanning trees, shortest paths and tree operations. It was written as coursework in four labs, and the implementation is split into one source file per lab.

## Files

| File | Contents |
|---|---|
| `Graph.h` | Class declaration |
| `GraphLab1Impl.cpp` | Lab 1: file parsing, graph representations, DFS/BFS, degrees, printing |
| `GraphLab2Impl.cpp` | Lab 2: directed graphs, connectivity, cycles, topological order, strongly connected components |
| `GraphLab3Impl.cpp` | Lab 3: weighted graphs, minimum spanning trees, shortest paths |
| `GraphLab4Impl.cpp` | Lab 4: trees, Prüfer codes, Borůvka's algorithm |
| `UnionFind.h` | Disjoint-set structure (union by size, path compression), header-only |

## Requirements

- A C++23 compiler. `getLeaves()` uses `std::ranges::to` (for example GCC 14 or newer). Everything else only needs C++20.
- No external libraries.

## Building

```
g++ -std=c++23 -Wall -Wextra GraphLab1Impl.cpp GraphLab2Impl.cpp GraphLab3Impl.cpp GraphLab4Impl.cpp main.cpp -o graph
```

The project does not include a `main()`. `main.cpp` stands for whatever file includes `Graph.h` and uses the class.

## Input Format

```
directed weighted
4
0 1 5
0 2 2
2 1 1
1 3 4
```

- **Line 1:** `directed` or `undirected`, followed by `weighted` or `unweighted`. The keywords are lowercase and case-sensitive.
- **Line 2:** the number of nodes `N` (at least 1). Nodes are labeled `0` to `N-1`.
- **Remaining lines:** one edge per line, `from to weight` for weighted graphs or `from to` for unweighted ones. Unweighted edges have weight 1. Weights are signed 64-bit integers.
- Blank lines are ignored, and Windows line endings are accepted.
- Self-loops, parallel edges and nodes without edges are allowed. A graph with no edges is valid.
- A malformed file throws `std::runtime_error` with the file name and line number.

## Usage

```cpp
#include <iostream>
#include "Graph.h"

int main() {
    const Graph g{"graph.txt"};

    const auto paths{g.getShortestPathsDijkstra(0)};
    for (std::size_t target{0}; target < paths.size(); ++target) {
        std::cout << "0 -> " << target << ": length " << g.getPathLength(paths[target]) << '\n';
    }
}
```

With the example input above, this prints:

```
0 -> 0: length 0
0 -> 1: length 3
0 -> 2: length 2
0 -> 3: length 7
```

A `Graph` cannot be copied or modified after construction. Functions that return a graph (the spanning tree functions and `getTreeFromPruferCode`) return it by value, so write `const Graph mst = g.getMSTKruskal();`.

## Functionality

### Lab 1: Basics

- `getIsolatedNodes()`, `getEndpoints()` (nodes with exactly one incident edge)
- `getDegree(node)` (undirected graphs only)
- `getDFS(start)`, `getBFS(start)`; both follow edge direction in directed graphs
- `printEdges()`, `printAdjacencyList()`, `printIncidenceMatrix()`, `printAdjacencyMatrix()`, `printDFS(start)`, `printBFS(start)`

Weights are shown in `printEdges()` and `printAdjacencyList()` for weighted graphs. The adjacency matrix holds weights, with 0 meaning no edge. The incidence matrix holds the weight at both ends for undirected edges, and minus the weight at the source and plus the weight at the target for directed edges.

### Lab 2: Directed Graphs

- `getInDegree(node)`, `getOutDegree(node)` (directed graphs only)
- `getKthOrderNeighbors(start, k)`: nodes at shortest-path distance exactly `k` edges; `k = 0` returns the node itself
- `isConnected()`: weak connectivity for directed graphs
- `hasCycle()`: works for directed and undirected graphs, and requires a connected graph
- `getTopologicalOrder()`: directed graphs only; throws if the graph has a cycle
- `getTarjanStrongConnect()`: strongly connected components, in the order Tarjan's algorithm completes them

### Lab 3: Weighted Graphs

- `getMSTKruskal()`, `getMSTPrim()`: connected, undirected, weighted graphs; each returns the spanning tree as a new `Graph`
- `getShortestPathsDijkstra(source)`: weighted graphs with no negative edges
- `getShortestPathsBellmanFord(source)`: directed, weighted graphs; throws on a negative cycle reachable from the source
- `getAllPairsShortestPathsJohnson()`: directed, weighted graphs; returns paths indexed `[source][target]`
- `getDistanceMatrixRoyFloydWarshall()`: directed, weighted graphs
- `getPathLength(path)`, `getPathLength(node, path)`: length of a path, using the cheapest edge between consecutive nodes

The single-source functions return one path per target node, indexed by target. An unreachable target gets an empty path, and its length is `Graph::INF`. The path to the source itself is `[source]`.

### Lab 4: Trees

A graph is a tree if it is connected, has no cycle and has `N - 1` edges. A directed tree also needs exactly one node with no incoming edges, which is its root. Undirected trees are rooted at node 0.

- `isTree()`
- `getParentArray()`: the root's entry is the largest `std::size_t` value
- `getLeaves()`: degree 1 in undirected trees, out-degree 0 in directed trees
- `getHeight()`: edges on the longest path from the root
- `getPreorder()`, `getInorder()`, `getPostorder()`: children are visited in the order their edges appear in the input file; for nodes with more than two children, inorder visits the first child's subtree, then the node, then the remaining children
- `getDiameter()`, `getCenter()`: counted in edges; the center is one or two nodes in ascending order
- `getPruferCode()`, `Graph::getTreeFromPruferCode(code)`: the code ignores edge direction, and decoding returns an undirected, unweighted tree and assumes the code is valid
- `getMSTBoruvka()`: undirected, weighted graphs; returns a minimum spanning forest with one tree per connected component

Height, diameter and center ignore weights, and diameter and center also ignore direction.

## Design

- Nodes are stored in a `std::vector` indexed by label and edges in a `std::deque`. Both are const after construction, which keeps the pointers between them valid.
- Each node holds pointers to its incoming and outgoing edges. An undirected edge appears in the lists of both endpoints.
- The incidence and adjacency matrices are built the first time they are needed and then cached. The results of `isConnected()`, `hasCycle()`, `isTree()` and the parent and depth arrays are cached as well.
- Prim's and Dijkstra's algorithms use `std::priority_queue` and skip stale entries instead of decreasing keys. Kruskal's and Borůvka's algorithms use `UnionFind`.
- `Graph::Weight` is `long long`.

## Error Handling

- `std::runtime_error`: the input file cannot be opened or is malformed.
- `std::domain_error`: the operation does not apply to this kind of graph (directed, undirected, weighted, connected or tree), or the data rules it out (negative edges in Dijkstra, negative cycles, a cycle found by `getTopologicalOrder()`, an invalid path in `getPathLength()`). The message names the function.
- `std::out_of_range`: a node index that does not exist, in the degree functions, Dijkstra, Bellman–Ford and `getPathLength()`.
- `getDFS()`, `getBFS()` and `getKthOrderNeighbors()` return an empty vector for an unknown start node.

## Known Limitations

- Self-loops are handled incompletely in the incidence matrix. A directed self-loop is recorded only as an incoming edge, so `getOutDegree()` does not count it, and an undirected self-loop counts once in `getDegree()`.
- In the adjacency matrix, an edge of weight 0 looks the same as no edge, and when parallel edges exist the last one read overwrites the others.
- Floyd–Warshall detects negative cycles after its main loops finish, so on larger graphs distances can overflow before the check runs.
- Graphs cannot be modified after they are loaded.
- Errors use standard exception types rather than dedicated classes.
