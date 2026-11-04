// Gădălean David, gdim2533, 521/1, Lab2

#include "Graph.h"
#include <iostream>

void show(const std::string& label, const std::vector<std::size_t>& nodes) {
    std::cout << label << ":";
    for (auto n : nodes) std::cout << ' ' << n;
    std::cout << '\n';
}

int main() {
    // Directed graph with cycles: 5 strongly connected components, node 9 has no out-edges.
    const Graph g{"/home/david/Documents/UBB-Git/ubb-graphalg-graph/scc.txt", true};

    g.printAdjacencyList();  // out-neighbors only
    g.printIncidenceMatrix();  // -1 = edge leaves the node, 1 = edge enters it

    std::cout << "\nnode: in/out degree\n";
    for (std::size_t i{0}; i < 10; ++i) std::cout << i << ": " << g.getInDegree(i) << '/' << g.getOutDegree(i) << '\n';

    std::cout << '\n';
    show("DFS from 0 (follows edge direction)", g.getDFS(0));
    show("DFS from 9 (sink, goes nowhere)", g.getDFS(9));
    show("BFS from 0", g.getBFS(0));
    show("2nd-order neighbors of 0", g.getKthOrderNeighbors(0, 2));
    std::cout << "weakly connected: " << std::boolalpha << g.isConnected() << '\n';
    std::cout << "has cycle: " << g.hasCycle() << '\n';

    std::cout << "\nstrongly connected components:\n";
    int n{0};
    for (const auto& component : g.getTarjanStrongConnect()) show("  #" + std::to_string(++n), component);

    try {
        g.getTopologicalOrder();
    } catch (const std::domain_error& e) {
        std::cout << "\ntopological order of the cyclic graph -> " << e.what() << '\n';
    }

    // Directed acyclic graph: now a topological order exists.
    const Graph dag{"/home/david/Documents/UBB-Git/ubb-graphalg-graph/dag.txt", true};
    std::cout << "\nDAG has cycle: " << dag.hasCycle() << '\n';
    show("DAG topological order", dag.getTopologicalOrder());
}