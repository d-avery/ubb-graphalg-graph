/* 
Gadalean David, gdim2533, 521/1, GraphLab4Impl.cpp
Graph class implementation, Lab 4: trees
*/
#include "Graph.h"

bool Graph::dfsUndirectedCycleHelper(const NodeRecord* node, const EdgeRecord* cameBy, std::vector<char>& visited) {
    visited[node->index] = true;
    for (const EdgeRecord* outEdge : node->outEdges) {
        if (outEdge == cameBy) continue;
        const NodeRecord* nextNode{outEdge->other(node)};
        if (visited[nextNode->index]) return true;
        if (dfsUndirectedCycleHelper(nextNode, outEdge, visited)) return true;
    }
    return false;
}

bool Graph::isTree() const {
    if (!mIsTree.has_value()) {
        mIsTree = isConnected() && !hasCycle() && mEdgesMaster.size() == mNodesMaster.size() - 1;
    }
    return mIsTree.value();
}

std::vector<std::size_t> Graph::getParentArray() const {
    if (!mHasParentArray) {

    }
}

