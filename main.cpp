// Gădălean David, gdim2533, 521/1, Lab2

#include <iostream>
#include "Graph.h"

using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    Graph testGraph{"/home/david/Documents/UBB/Y2S1/GraphAlg/Lab1/test"s, true};

    testGraph.printEdges();
    //testGraph.printAdjacencyList();
    testGraph.printIncidenceMatrix();
    testGraph.printAdjacencyMatrix();
    auto isolatedNodes = testGraph.getIsolatedNodes();
    auto endpoints = testGraph.getEndpoints();
    auto twoDegree = testGraph.getOutDegree(2);

    testGraph.dfs(0);

    testGraph.bfs(0);
    return 0;
}
