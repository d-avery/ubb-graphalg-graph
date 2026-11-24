// Gădălean David, gdim2533, 521/1, Lab2

#include "Graph.h"
#include <iostream>

void show(const std::string& label, const std::vector<std::size_t>& nodes) {
    std::cout << label << ":";
    for (auto n : nodes) std::cout << ' ' << n;
    std::cout << '\n';
}

int main() {
    // directed graph with cycles, 5 strongly connected components, node 9 leaf
    // const Graph g{"/home/david/Documents/UBB-Git/ubb-graphalg-graph/scc.txt", true};
    //
    // g.printAdjacencyList();
    // g.printIncidenceMatrix();
    //
    // std::cout << "\nnode: in/out degree\n";
    // for (std::size_t i{0}; i < 10; ++i) std::cout << i << ": " << g.getInDegree(i) << '/' << g.getOutDegree(i) << '\n';
    //
    // std::cout << '\n';
    // g.printDFS(0);
    // g.printBFS(0);
    // show("2nd-order neighbors of 0", g.getKthOrderNeighbors(0, 2));
    // std::cout << "weakly connected: " << g.isConnected() << '\n';
    // std::cout << "has cycle: " << g.hasCycle() << '\n';
    //
    // std::cout << "\nstrongly connected components:\n";
    // int n{0};
    // for (const auto& component : g.getTarjanStrongConnect()) {
    //     show("  #" + std::to_string(++n), component);
    // }
    //
    // try {
    //     g.getTopologicalOrder();
    // } catch (const std::domain_error& e) {
    //     std::cout << e.what() << '\n';
    // }
    //
    // // directed acyclic graph, topological order exists
    // const Graph dag{"/home/david/Documents/UBB-Git/ubb-graphalg-graph/dag.txt", true};
    // std::cout << "\nDAG has cycle: " << dag.hasCycle() << '\n';
    // show("DAG topological order", dag.getTopologicalOrder());
}