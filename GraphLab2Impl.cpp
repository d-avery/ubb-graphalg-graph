/* 
Gadalean David, gdim2533, 521/1, Graph.cpp
Graph class implementation, Lab 2: directed graphs + traversal
*/
#include <stdexcept>
#include <algorithm>
#include <stack>
#include "Graph.h"

std::vector<std::size_t> Graph::getKthOrderNeighbors(std::size_t startIndex, std::size_t k) const {
    if (k == 0) return getNode(startIndex) ? std::vector{startIndex} : std::vector<std::size_t>();
    return bfsHelper(startIndex, k);
}

bool Graph::isConnected() const {
    if (!mIsConnected.has_value()) {
        std::vector<bool> visited(mNodesMaster.size(), false);
        std::vector<std::size_t> dfsWeakOrder;
        dfsWeakHelper(getNode(0), visited, dfsWeakOrder);
        mIsConnected = dfsWeakOrder.size() == mNodesMaster.size();
    }
    return mIsConnected.value();
}

bool Graph::hasCycle() const {
    if (!isConnected()) throw std::domain_error("graph is disconnected, hasCycle() works for connected graphs");

    if (!mHasCycle.has_value()) {
        if (!mIsDirected) {
            std::vector<char> visited(mNodesMaster.size(), false);
            for (const NodeRecord& node : mNodesMaster) {
                if (!visited[node.index] && dfsUndirectedCycleHelper(&node, nullptr, visited)) mHasCycle = true;
            }
            mHasCycle = false;
        } else {
            std::vector marks(mNodesMaster.size(), NodeVisitStatus::Unvisited);
            std::vector<std::size_t> order;

            for (const NodeRecord& node : mNodesMaster) {
                if (marks[node.index] == NodeVisitStatus::Unvisited && dfsCycleHelper(&node, marks, order)) mHasCycle = true;
            }
            mHasCycle = false;
        }
    }

    return mHasCycle.value();
}

std::vector<std::size_t> Graph::getTopologicalOrder() const {
    if (!mIsDirected) throw std::domain_error("graph is undirected, getTopologicalOrder() works for directed graphs");

    std::vector marks(mNodesMaster.size(), NodeVisitStatus::Unvisited);
    std::vector<std::size_t> order;

    for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
        const NodeRecord* node{getNode(i)};
        if (marks[node->index] == NodeVisitStatus::Unvisited && dfsCycleHelper(node, marks, order)) {
            throw std::domain_error("graph has cycle(s), getTopologicalOrder() works for cycle-less graphs");
        }
    }

    std::ranges::reverse(order);

    return order;
}

std::vector<std::vector<std::size_t>> Graph::getTarjanStrongConnect() const {
    if (!mIsDirected) throw std::domain_error("graph is undirected, getTarjanStrongConnect() works for directed graphs");
    std::vector<std::vector<std::size_t>> components;
    std::vector nodeEntryTime(mNodesMaster.size(), SENTINEL);
    std::vector nodeLowEntryTime(mNodesMaster.size(), SENTINEL);
    std::stack<std::size_t> stack;
    std::vector<char> onStack(mNodesMaster.size(), false);
    std::size_t time{0};

    for (const NodeRecord& node : mNodesMaster) {
        if (nodeEntryTime[node.index] == SENTINEL) {
            dfsSCCHelper(&node, components, stack, onStack, time, nodeEntryTime, nodeLowEntryTime);
        }
    }

    return components;
}

void Graph::dfsWeakHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsWeakOrder) {
    visited[node->index] = true;
    dfsWeakOrder.push_back(node->index);

    for (auto* list : {&node->inEdges, &node->outEdges}) {
        for (const EdgeRecord* edge : *list) {
            const NodeRecord* nextNode{edge->other(node)};
            if (!visited[nextNode->index]) {
                dfsWeakHelper(nextNode, visited, dfsWeakOrder);
            }
        }
    }
}

bool Graph::dfsCycleHelper(const NodeRecord* node, std::vector<NodeVisitStatus>& marks, std::vector<std::size_t>& finishOrder) {
    marks[node->index] = NodeVisitStatus::InProgress;
    bool cycle{false};
    for (const EdgeRecord* outEdge : node->outEdges) {
        const NodeRecord* nextNode{outEdge->other(node)};
        if (marks[nextNode->index] == NodeVisitStatus::InProgress) cycle = true;
        else if (marks[nextNode->index] == NodeVisitStatus::Unvisited)
            cycle |= dfsCycleHelper(
                nextNode, marks, finishOrder);
    }
    marks[node->index] = NodeVisitStatus::Done;
    finishOrder.push_back(node->index);
    return cycle;
}

void Graph::dfsSCCHelper(const NodeRecord* currNode, std::vector<std::vector<std::size_t>>& components,
                         std::stack<std::size_t>& stack, std::vector<char>& onStack, std::size_t& time,
                         std::vector<std::size_t>& nodeEntryTime, std::vector<std::size_t>& nodeLowEntryTime) {
    ++time;
    nodeEntryTime[currNode->index] = time;
    nodeLowEntryTime[currNode->index] = time;
    stack.push(currNode->index);
    onStack[currNode->index] = true;
    for (const EdgeRecord* outEdge : currNode->outEdges) {
        const NodeRecord* nextNode{outEdge->other(currNode)};
        if (nodeEntryTime[nextNode->index] == SENTINEL) {
            dfsSCCHelper(nextNode, components, stack, onStack, time, nodeEntryTime, nodeLowEntryTime);
            nodeLowEntryTime[currNode->index] = std::min(nodeLowEntryTime[currNode->index], nodeLowEntryTime[nextNode->index]);
        } else if (nodeEntryTime[nextNode->index] < nodeEntryTime[currNode->index] && onStack[nextNode->index]) {
            nodeLowEntryTime[currNode->index] = std::min(nodeLowEntryTime[currNode->index], nodeEntryTime[nextNode->index]);
        }
    }
    if (nodeLowEntryTime[currNode->index] == nodeEntryTime[currNode->index]) {
        components.emplace_back();
        while (!stack.empty() && nodeEntryTime[stack.top()] >= nodeEntryTime[currNode->index]) {
            components.back().push_back(stack.top());
            onStack[stack.top()] = false;
            stack.pop();
        }
    }
}
