/* 
Gadalean David, gdim2533, 521/1, GraphLab4Impl.cpp
Graph class implementation, Lab 4: trees
*/
#include <queue>
#include <stdexcept>
#include <algorithm>
#include <ranges>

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

        if (mIsTree.value()) {
            if (!mIsDirected) {
                mTreeRoot = 0;
            } else {
                const auto isRoot{[](const NodeRecord& node) { return node.inEdges.empty(); }};
                if (std::ranges::count_if(mNodesMaster, isRoot) == 1) mTreeRoot = std::ranges::find_if(mNodesMaster, isRoot)->index;
                else mIsTree = false;
            }
        }
    }
    return mIsTree.value();
}

std::size_t Graph::getTreeRoot() const {
    if (!isTree()) throw std::domain_error("graph is not a tree");
    return mTreeRoot;
}

// also secretly caches a depth array
std::vector<std::size_t> Graph::getParentArray() const {
    if (!isTree()) throw std::domain_error("graph is not a tree, getParentArray() works for trees");

    if (!mHasParentAndDepthArrays) {
        std::size_t root{getTreeRoot()};

        mParentArray.assign(mNodesMaster.size(), SENTINEL);
        mDepthArray.assign(mNodesMaster.size(), 0);
        std::vector<char> visited(mNodesMaster.size(), false);
        std::queue<const NodeRecord*> q;

        visited[root] = true;
        q.push(getNode(root));

        while (!q.empty()) {
            const NodeRecord* current{q.front()};
            q.pop();

            for (const auto* list : {&current->outEdges, &current->inEdges}) {
                for (const EdgeRecord* edge : *list) {
                    const NodeRecord* nextNode{edge->other(current)};
                    if (!visited[nextNode->index]) {
                        visited[nextNode->index] = true;
                        mParentArray[nextNode->index] = current->index;
                        mDepthArray[nextNode->index] = mDepthArray[current->index] + 1;
                        q.push(nextNode);
                    }
                }
            }
        }

        mHasParentAndDepthArrays = true;
    }

    return mParentArray;
}

std::vector<std::size_t> Graph::getLeaves() const {
    if (!isTree()) throw std::domain_error("graph is not a tree");

    // auto leafFilter{mIsDirected ? [](const NodeRecord& node) {
    //     return node.outEdges.empty();
    // } : [](const NodeRecord& node){
    //     return node.outEdges.size() == 1;
    // }}; too evil?

    std::size_t leafOutDegree{mIsDirected ? 0u : 1u};
    return mNodesMaster
        | std::views::filter([leafOutDegree](const NodeRecord& node) { return node.outEdges.size() == leafOutDegree; })
        | std::views::transform([](const NodeRecord& node) { return node.index; })
        | std::ranges::to<std::vector>();
}

std::size_t Graph::getHeight() const {
    if (!isTree()) throw std::domain_error("graph is not a tree");
    buildParentAndDepthArrays();

    return std::ranges::max(mDepthArray);
}




