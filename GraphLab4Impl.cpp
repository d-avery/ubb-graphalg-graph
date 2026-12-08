/*
Gadalean David, gdim2533, 521/1, GraphLab4Impl.cpp
Graph class implementation, Lab 4: trees
*/
#include <queue>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <ranges>

#include "UnionFind.h"
#include "Graph.h"

namespace {
std::size_t indexOfMax(const std::vector<std::size_t>& values) {
    return static_cast<std::size_t>(std::ranges::max_element(values) - values.begin());
}
}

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

void Graph::requireTree(const char* operation) const {
    if (!isTree()) throw std::domain_error(std::string(operation) + " works only with trees");
}

std::size_t Graph::getTreeRoot() const {
    requireTree(__func__);
    return mTreeRoot;
}

void Graph::treeBfs(std::size_t source, std::vector<std::size_t>& dist, std::vector<std::size_t>* parent) const {
    dist.assign(mNodesMaster.size(), SENTINEL);
    if (parent) parent->assign(mNodesMaster.size(), SENTINEL);
    std::queue<const NodeRecord*> q;

    dist[source] = 0;
    q.push(getNode(source));

    while (!q.empty()) {
        const NodeRecord* current{q.front()};
        q.pop();

        for (const auto* list : {&current->outEdges, &current->inEdges}) {
            for (const EdgeRecord* edge : *list) {
                const NodeRecord* nextNode{edge->other(current)};
                if (dist[nextNode->index] == SENTINEL) {
                    dist[nextNode->index] = dist[current->index] + 1;
                    if (parent) (*parent)[nextNode->index] = current->index;
                    q.push(nextNode);
                }
            }
        }
    }
}

void Graph::buildParentAndDepthArrays() const {
    if (mHasParentAndDepthArrays) return;

    treeBfs(getTreeRoot(), mDepthArray, &mParentArray);

    mHasParentAndDepthArrays = true;
}

std::vector<std::size_t> Graph::getParentArray() const {
    requireTree(__func__);
    buildParentAndDepthArrays();

    return mParentArray;
}

std::vector<std::size_t> Graph::getLeaves() const {
    requireTree(__func__);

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
    requireTree(__func__);
    buildParentAndDepthArrays();

    return std::ranges::max(mDepthArray);
}

void Graph::preorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order) {
    order.push_back(node->index);
    for (const EdgeRecord* outEdge : node->outEdges) {
        const NodeRecord* child{outEdge->other(node)};
        if (child != parent) preorderHelper(child, node, order);
    }
}

void Graph::inorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order) {
    bool placed{false};
    for (const EdgeRecord* outEdge : node->outEdges) {
        const NodeRecord* child{outEdge->other(node)};
        if (child == parent) continue;
        inorderHelper(child, node, order);
        if (!placed) {
            order.push_back(node->index);
            placed = true;
        }
    }
    if (!placed) order.push_back(node->index);
}

void Graph::postorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order) {
    for (const EdgeRecord* outEdge : node->outEdges) {
        const NodeRecord* child{outEdge->other(node)};
        if (child != parent) postorderHelper(child, node, order);
    }
    order.push_back(node->index);
}

std::vector<std::size_t> Graph::getPreorder() const {
    requireTree(__func__);

    std::vector<std::size_t> order;
    preorderHelper(getNode(getTreeRoot()), nullptr, order);

    return order;
}

std::vector<std::size_t> Graph::getInorder() const {
    requireTree(__func__);

    std::vector<std::size_t> order;
    inorderHelper(getNode(getTreeRoot()), nullptr, order);

    return order;
}

std::vector<std::size_t> Graph::getPostorder() const {
    requireTree(__func__);

    std::vector<std::size_t> order;
    postorderHelper(getNode(getTreeRoot()), nullptr, order);

    return order;
}

std::size_t Graph::getDiameter() const {
    requireTree(__func__);

    std::vector<std::size_t> dist;
    treeBfs(getTreeRoot(), dist, nullptr);
    treeBfs(indexOfMax(dist), dist, nullptr);

    return std::ranges::max(dist);
}

std::vector<std::size_t> Graph::getCenter() const {
    requireTree(__func__);

    std::vector<std::size_t> dist;
    std::vector<std::size_t> parent;
    treeBfs(getTreeRoot(), dist, nullptr);
    treeBfs(indexOfMax(dist), dist, &parent);

    const std::size_t diameter{std::ranges::max(dist)};
    std::size_t middle{indexOfMax(dist)};
    for (std::size_t step{0}; step < diameter / 2; ++step) middle = parent[middle];

    std::vector<std::size_t> center{middle};
    if (diameter % 2 == 1) center.push_back(parent[middle]);
    std::ranges::sort(center);

    return center;
}

std::vector<std::size_t> Graph::getPruferCode() const {
    requireTree(__func__);

    const std::size_t nodeCount{mNodesMaster.size()};
    if (nodeCount <= 2) return {};

    std::vector<std::size_t> dist;
    std::vector<std::size_t> parent;
    treeBfs(nodeCount - 1, dist, &parent);

    std::vector<std::size_t> degree(nodeCount);
    for (const NodeRecord& node : mNodesMaster) {
        degree[node.index] = node.outEdges.size() + (mIsDirected ? node.inEdges.size() : 0u);
    }

    std::vector<std::size_t> code;
    code.reserve(nodeCount - 2);

    std::size_t pointer{0};
    while (degree[pointer] != 1) ++pointer;
    std::size_t leaf{pointer};

    for (std::size_t i{0}; i + 2 < nodeCount; ++i) {
        const std::size_t next{parent[leaf]};
        code.push_back(next);
        if (--degree[next] == 1 && next < pointer) {
            leaf = next;
        } else {
            ++pointer;
            while (degree[pointer] != 1) ++pointer;
            leaf = pointer;
        }
    }

    return code;
}

Graph Graph::getTreeFromPruferCode(const std::vector<std::size_t>& pruferCode) {
    const std::size_t nodeCount{pruferCode.size() + 2};

    ParsedGraph parsed;
    parsed.nodes.reserve(nodeCount);
    for (std::size_t i{0}; i < nodeCount; ++i) parsed.nodes.emplace_back(i);

    std::vector<std::size_t> degree(nodeCount, 1);
    for (std::size_t node : pruferCode) ++degree[node];

    std::size_t pointer{0};
    while (degree[pointer] != 1) ++pointer;
    std::size_t leaf{pointer};

    for (std::size_t node : pruferCode) {
        addEdge(parsed, leaf, node, 1);
        if (--degree[node] == 1 && node < pointer) {
            leaf = node;
        } else {
            ++pointer;
            while (degree[pointer] != 1) ++pointer;
            leaf = pointer;
        }
    }
    addEdge(parsed, leaf, nodeCount - 1, 1);

    return Graph{std::move(parsed)};
}

Graph Graph::getMSTBoruvka() const {
    requireUndirected(__func__);
    requireWeighted(__func__);

    UnionFind sets{mNodesMaster.size()};
    std::vector<const EdgeRecord*> forest;

    auto isCheaper{[](const EdgeRecord* edgeA, const EdgeRecord* edgeB) {
        return edgeA->weight != edgeB->weight ? edgeA->weight < edgeB->weight : edgeA->index < edgeB->index;
    }};

    bool merged{true};
    while (merged) {
        std::vector<const EdgeRecord*> cheapest(mNodesMaster.size(), nullptr);
        for (const EdgeRecord& edge : mEdgesMaster) {
            const std::size_t componentA{sets.find(edge.from->index)};
            const std::size_t componentB{sets.find(edge.to->index)};
            if (componentA == componentB) continue;
            for (std::size_t component : {componentA, componentB}) {
                if (!cheapest[component] || isCheaper(&edge, cheapest[component])) cheapest[component] = &edge;
            }
        }

        merged = false;
        for (const EdgeRecord* edge : cheapest) {
            if (edge && sets.unite(edge->from->index, edge->to->index)) {
                forest.push_back(edge);
                merged = true;
            }
        }
    }

    return buildSubgraph(forest);
}