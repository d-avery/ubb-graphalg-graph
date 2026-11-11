/* Gădălean David, gdim2533, 521/1
Graph.h
*/

#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <queue>
#include <deque>
#include <algorithm>
#include <unordered_map>
#include <stdexcept>
#include <cassert>
#include <limits>
#include <stack>
#include <sstream>
#include <ranges>
#include "UnionFind.h"

class Graph {
    struct EdgeRecord; // forward declaration for struct NodeRecord

    using Weight = long long;
    static constexpr auto INF{std::numeric_limits<Weight>::max()};
    static constexpr auto SENTINEL{std::numeric_limits<std::size_t>::max()};

    struct NodeRecord {
        std::size_t index{};
        std::vector<EdgeRecord*> outEdges{};
        std::vector<EdgeRecord*> inEdges{};
        NodeRecord(std::size_t index) : index{index} {}
    };

    struct EdgeRecord {
        NodeRecord* from{nullptr};
        NodeRecord* to{nullptr};
        std::size_t index{};
        Weight weight{1};

        EdgeRecord(NodeRecord* from, NodeRecord* to, std::size_t index, Weight weight)
            : from{from}, to{to}, index{index}, weight{weight} {}

        NodeRecord* other(const NodeRecord* node) const {
            assert(node == from || node == to);
            return node == from ? to : from;
        }
    };

    enum class Connection : int {
        Disconnected = 0,
        Out          = -1,
        In           = 1,
        Mutual       = 2
    };

    enum class NodeVisitStatus {
        Unvisited,
        InProgress,
        Done
    };

    // used in Prim MST algorithm
    struct EdgeCandidate {
        Weight weight;
        const NodeRecord* target;
        const EdgeRecord* edge;

        bool operator()(const EdgeCandidate& candidateA, const EdgeCandidate& candidateB) const {
            return candidateA.weight > candidateB.weight;
        }
    };

    // used in Dijkstra shortest path algorithm
    struct DistanceToNode {
        Weight distance;
        const NodeRecord* node;

        bool operator()(const DistanceToNode& distA, const DistanceToNode& distB) const {
            return distA.distance > distB.distance;
        }
    };

    bool isDirected{false};
    bool isWeighted{false};
    std::size_t mLargestNodeIndex{0};
    std::deque<NodeRecord> mNodesMaster{};
    std::deque<EdgeRecord> mEdgesMaster{};
    std::unordered_map<std::size_t, NodeRecord*> mNodeLookup{};

    // adjacency list is now represented by storing in- and out-edges for each node
    // so it works with directed graphs and allows for easy edge data member access!!!
    // no need for mHasAdjacencyList, it is built in the constructor. if THAT fails we've got bigger problems

    mutable std::vector<std::vector<Connection>> mIncidenceMatrix{};
    mutable bool mHasIncidenceMatrix{false};

    mutable std::vector<std::vector<long long>> mAdjacencyMatrix{};
    mutable bool mHasAdjacencyMatrix{false};

    NodeRecord* getNode(std::size_t index) {
        auto it{mNodeLookup.find(index)};
        if (it != mNodeLookup.end()) return it->second;
        return nullptr;
    }

    const NodeRecord* getNode(std::size_t index) const {
        auto it{mNodeLookup.find(index)};
        if (it != mNodeLookup.end()) return it->second;
        return nullptr;
    }

    NodeRecord* addNode(std::size_t index) {
        if (NodeRecord* existingNode = getNode(index)) return existingNode;

        mNodesMaster.emplace_back(index);
        mNodeLookup[index] = &mNodesMaster.back();

        return &mNodesMaster.back();
    }

    void buildIncidenceMatrix() const {
        if (mHasIncidenceMatrix) return;

        mIncidenceMatrix.assign(mLargestNodeIndex + 1, std::vector(mEdgesMaster.size(), Connection::Disconnected));

        for (const EdgeRecord& edge : mEdgesMaster) {
            mIncidenceMatrix[edge.from->index][edge.index] = isDirected ? Connection::Out : Connection::Mutual;
            mIncidenceMatrix[edge.to->index][edge.index] = isDirected ? Connection::In : Connection::Mutual;
        }

        mHasIncidenceMatrix = true;
    }

    void buildAdjacencyMatrix() const {
        if (mHasAdjacencyMatrix) return;

        mAdjacencyMatrix.assign(mLargestNodeIndex + 1, std::vector<long long>(mLargestNodeIndex + 1, 0));

        for (const EdgeRecord& edge : mEdgesMaster) {
            mAdjacencyMatrix[edge.from->index][edge.to->index] = edge.weight;
            if (!isDirected) mAdjacencyMatrix[edge.to->index][edge.from->index] = edge.weight;
        }

        mHasAdjacencyMatrix = true;
    }

    static void dfsHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsOrder) {
        visited[node->index] = true;
        dfsOrder.push_back(node->index);
        for (EdgeRecord* outEdge : node->outEdges) {
            NodeRecord* nextNode{outEdge->other(node)};
            if (!visited[nextNode->index]) {
                dfsHelper(nextNode, visited, dfsOrder);
            }
        }
    }

    // direction-ignoring DFS traversal for checking connectivity (weak connectivity for directed graphs)
    static void dfsWeakHelper(const NodeRecord* node, std::vector<bool>& visited,
                              std::vector<std::size_t>& dfsWeakOrder) {
        visited[node->index] = true;
        dfsWeakOrder.push_back(node->index);

        for (auto* list : {&node->inEdges, &node->outEdges}) {
            for (EdgeRecord* edge : *list) {
                NodeRecord* nextNode{edge->other(node)};
                if (!visited[nextNode->index]) {
                    dfsWeakHelper(nextNode, visited, dfsWeakOrder);
                }
            }
        }
    }

    // only for directed graphs
    static bool dfsCycleHelper(const NodeRecord* node, std::vector<NodeVisitStatus>& marks,
                               std::vector<std::size_t>& finishOrder) {
        marks[node->index] = NodeVisitStatus::InProgress;
        bool cycle{false};
        for (const EdgeRecord* outEdge : node->outEdges) {
            const NodeRecord* nextNode{outEdge->other(node)};
            if (marks[nextNode->index] == NodeVisitStatus::InProgress) cycle = true;
            else if (marks[nextNode->index] == NodeVisitStatus::Unvisited) cycle |= dfsCycleHelper(
                nextNode, marks, finishOrder);
        }
        marks[node->index] = NodeVisitStatus::Done;
        finishOrder.push_back(node->index);
        return cycle;
    }

    static void dfsSCCHelper(const NodeRecord* currNode, std::vector<std::vector<std::size_t>>& components,
                             std::stack<std::size_t>& stack, std::vector<char>& onStack, std::size_t& time,
                             std::vector<std::size_t>& nodeEntryTime, std::vector<std::size_t>& nodeLowEntryTime) {
        ++time;
        nodeEntryTime[currNode->index] = time;
        nodeLowEntryTime[currNode->index] = time;
        stack.push(currNode->index);
        onStack[currNode->index] = true;
        for (EdgeRecord* outEdge : currNode->outEdges) {
            NodeRecord* nextNode{outEdge->other(currNode)};
            if (nodeEntryTime[nextNode->index] == SENTINEL) {
                dfsSCCHelper(nextNode, components, stack, onStack, time, nodeEntryTime, nodeLowEntryTime);
                nodeLowEntryTime[currNode->index] = std::min(nodeLowEntryTime[currNode->index],
                                                             nodeLowEntryTime[nextNode->index]);
            } else if (nodeEntryTime[nextNode->index] < nodeEntryTime[currNode->index] && onStack[nextNode->index]) {
                nodeLowEntryTime[currNode->index] = std::min(nodeLowEntryTime[currNode->index],
                                                             nodeEntryTime[nextNode->index]);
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

    // k = 0: return bfs traversal of full graph from startIndex
    // k > 0: return k-th order neighbors from startIndex
    std::vector<std::size_t> bfsHelper(std::size_t startIndex, std::size_t k = 0) const {
        const NodeRecord* startNode{getNode(startIndex)};
        if (!startNode) return {};

        std::vector dist(mLargestNodeIndex + 1, SENTINEL);
        dist[startNode->index] = 0;
        std::queue<const NodeRecord*> q;

        q.push(startNode);

        std::vector<std::size_t> result;
        if (k == 0) result.push_back(startIndex);
        while (!q.empty()) {
            const NodeRecord* current{q.front()};
            q.pop();
            if (k != 0 && dist[current->index] >= k) break;

            for (EdgeRecord* outEdge : current->outEdges) {
                NodeRecord* nextNode{outEdge->other(current)};
                if (dist[nextNode->index] == SENTINEL) {
                    dist[nextNode->index] = dist[current->index] + 1;
                    q.push(nextNode);
                    if (k == 0 || dist[nextNode->index] == k) result.push_back(nextNode->index);
                }
            }
        }
        return result;
    }

    std::size_t getDegreeHelper(std::size_t index, Connection mode) const {
        if (mode == Connection::Mutual && isDirected) throw std::domain_error(
            "graph is directed, use getInDegree() or getOutDegree()");
        if (mode != Connection::Mutual && !isDirected) throw std::domain_error("graph is undirected, use getDegree()");
        buildIncidenceMatrix();

        std::size_t degree{0};

        for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
            if (mIncidenceMatrix.at(index)[j] == mode) ++degree;
        }

        return degree;
    }

public:
    // this is public, for returning by getters. internal edge (with pointers to nodes) now called EdgeRecord
    struct Edge {
        std::size_t from;
        std::size_t to;
        long long weight;

        explicit Edge(const EdgeRecord* edgeRecord)
            : from{edgeRecord->from->index}, to{edgeRecord->to->index}, weight{edgeRecord->weight} {}
    };

    explicit Graph(const std::string& filename) {
        std::ifstream fin{filename};
        if (!fin) throw std::runtime_error("can't open " + filename);

        std::size_t lineNumber{0};
        auto fail = [&](const std::string& message) {
            throw std::runtime_error(filename + ":" + std::to_string(lineNumber) + ": " + message);
        };
        // next non-blank line; false at end of file
        auto readLine = [&](std::string& line) {
            while (std::getline(fin, line)) {
                ++lineNumber;
                if (line.find_first_not_of(" \t\r") != std::string::npos) return true;
            }
            return false;
        };

        // header: "directed/undirected weighted/unweighted"
        std::string line;
        if (!readLine(line)) throw std::runtime_error(filename + ": file is empty");
        {
            std::istringstream in{line};
            std::string direction, weighting, extra;
            if (!(in >> direction >> weighting) || (in >> extra))
                fail("expected header \"directed/undirected weighted/unweighted\"");
            if (direction != "directed" && direction != "undirected") fail("unknown graph type \"" + direction + "\"");
            if (weighting != "weighted" && weighting != "unweighted") fail("unknown weighting \"" + weighting + "\"");
            isDirected = direction == "directed";
            isWeighted = weighting == "weighted";
        }

        // edges: "from to weight" (weighted) or "from to" (unweighted, every weight is 1)
        while (readLine(line)) {
            std::istringstream in{line};
            long long from{0}, to{0}, weight{1};
            std::string extra;
            if (!(in >> from >> to) || (isWeighted && !(in >> weight)) || (in >> extra))
                fail(isWeighted ? "expected \"from to weight\"" : "expected \"from to\"");
            if (from < 0 || to < 0) fail("node labels must be non-negative");

            NodeRecord* a{addNode(static_cast<std::size_t>(from))};
            NodeRecord* b{addNode(static_cast<std::size_t>(to))};
            mEdgesMaster.emplace_back(a, b, mEdgesMaster.size(), weight);

            a->outEdges.push_back(&mEdgesMaster.back());
            b->inEdges.push_back(&mEdgesMaster.back());
            if (!isDirected && a != b) {
                b->outEdges.push_back(&mEdgesMaster.back());
                a->inEdges.push_back(&mEdgesMaster.back());
            }

            mLargestNodeIndex = std::max({mLargestNodeIndex, a->index, b->index});
        }

        if (mEdgesMaster.empty()) throw std::runtime_error(filename + ": no edges read");

        for (std::size_t i{0}; i < mLargestNodeIndex; ++i) addNode(i);
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    [[nodiscard]] std::vector<std::size_t> getIsolatedNodes() const {
        buildAdjacencyMatrix();
        std::vector<std::size_t> isolatedNodes;

        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            bool connectedNode{false};
            for (std::size_t j{0}; j < mLargestNodeIndex + 1; ++j) {
                if (mAdjacencyMatrix[i][j] || mAdjacencyMatrix[j][i]) {
                    connectedNode = true;
                }
            }
            if (!connectedNode) isolatedNodes.push_back(i);
        }

        return isolatedNodes;
    }

    [[nodiscard]] std::vector<std::size_t> getEndpoints() const {
        buildIncidenceMatrix();
        std::vector<std::size_t> endpoints;

        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            std::size_t connectedEdges{0};
            for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
                if (mIncidenceMatrix[i][j] != Connection::Disconnected) ++connectedEdges;
            }
            if (connectedEdges == 1) endpoints.push_back(i);
        }

        return endpoints;
    }

    [[nodiscard]] std::size_t getDegree(std::size_t index) const {
        return getDegreeHelper(index, Connection::Mutual);
    }

    [[nodiscard]] std::size_t getInDegree(std::size_t index) const {
        return getDegreeHelper(index, Connection::In);
    }

    [[nodiscard]] std::size_t getOutDegree(std::size_t index) const {
        return getDegreeHelper(index, Connection::Out);
    }

    [[nodiscard]] std::vector<std::size_t> getDFS(std::size_t startIndex) const {
        const NodeRecord* startNode{getNode(startIndex)};
        if (!startNode) return {};

        std::vector<bool> visited(mLargestNodeIndex + 1, false);
        std::vector<std::size_t> dfsOrder;
        dfsHelper(startNode, visited, dfsOrder);

        return dfsOrder;
    }

    // if graph is directed, checks weak connectivity
    [[nodiscard]] bool isConnected() const {
        std::vector<bool> visited(mLargestNodeIndex + 1, false);
        std::vector<std::size_t> dfsWeakOrder;
        dfsWeakHelper(getNode(0), visited, dfsWeakOrder);
        return dfsWeakOrder.size() == mNodesMaster.size();
    }

    [[nodiscard]] bool hasCycle() const {
        if (!isDirected) throw std::domain_error("graph is undirected, hasCycle() works for directed graphs");
        if (!isConnected()) throw std::domain_error("graph is disconnected, hasCycle() works for connected graphs");

        std::vector marks(mLargestNodeIndex + 1, NodeVisitStatus::Unvisited);
        std::vector<std::size_t> order;

        for (const NodeRecord& node : mNodesMaster) {
            if (marks[node.index] == NodeVisitStatus::Unvisited && dfsCycleHelper(&node, marks, order)) return true;
        }

        return false;
    }

    [[nodiscard]] std::vector<std::size_t> getTopologicalOrder() const {
        if (!isDirected) throw
            std::domain_error("graph is undirected, getTopologicalOrder() works for directed graphs");

        std::vector marks(mLargestNodeIndex + 1, NodeVisitStatus::Unvisited);
        std::vector<std::size_t> order;

        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            const NodeRecord* node{getNode(i)};
            if (marks[node->index] == NodeVisitStatus::Unvisited && dfsCycleHelper(node, marks, order))
                throw std::domain_error("graph has cycle(s), getTopologicalOrder() works for cycle-less graphs");
        }

        std::ranges::reverse(order);

        return order;
    }

    [[nodiscard]] std::vector<std::size_t> getBFS(std::size_t startIndex) const {
        return bfsHelper(startIndex);
    }

    [[nodiscard]] std::vector<std::size_t> getKthOrderNeighbors(std::size_t startIndex, std::size_t k) const {
        if (k == 0) return getNode(startIndex) ? std::vector{startIndex} : std::vector<std::size_t>();
        return bfsHelper(startIndex, k);
    }

    [[nodiscard]] std::vector<std::vector<std::size_t>> getTarjanStrongConnect() const {
        if (!isDirected) throw std::domain_error("graph is undirected, getTarjanStrongConnect() works for directed graphs");
        std::vector<std::vector<std::size_t>> components;
        std::vector nodeEntryTime(mLargestNodeIndex + 1, SENTINEL);
        std::vector nodeLowEntryTime(mLargestNodeIndex + 1, SENTINEL);
        std::stack<std::size_t> stack;
        std::vector<char> onStack(mLargestNodeIndex + 1, false);
        std::size_t time{0};

        for (const NodeRecord& node : mNodesMaster) {
            if (nodeEntryTime[node.index] == SENTINEL) {
                dfsSCCHelper(&node, components, stack, onStack, time, nodeEntryTime, nodeLowEntryTime);
            }
        }

        return components;
    }

    [[nodiscard]] std::vector<Edge> getMSTKruskal() const {
        if (!isConnected() || isDirected || !isWeighted) throw std::domain_error("MST functions work only with connected, undirected and weighted graphs");
        std::vector<const EdgeRecord*> sortedEdges;
        std::ranges::transform(mEdgesMaster, std::back_inserter(sortedEdges), [](const EdgeRecord& edge){ return &edge; });
        std::ranges::sort(sortedEdges, [](const EdgeRecord* edgeA, const EdgeRecord* edgeB) { return edgeA->weight < edgeB->weight; });

        UnionFind sets{mLargestNodeIndex + 1};
        std::vector<Edge> tree;

        for (const EdgeRecord* edge : sortedEdges) {
            if (sets.unite(edge->from->index, edge->to->index)) {
                tree.emplace_back(edge);
                if (sets.componentCount() == 1) break;
            }
        }

        return tree;
    }

    [[nodiscard]] std::vector<Edge> getMSTPrim() const {
        if (!isConnected() || isDirected || !isWeighted) throw std::domain_error("MST functions work only with connected, undirected and weighted graphs");
        const NodeRecord* start{getNode(0)};
        std::vector<char> inTree(mLargestNodeIndex+1, false);
        std::vector<Edge> tree;
        std::priority_queue<EdgeCandidate, std::vector<EdgeCandidate>, EdgeCandidate> candidates;

        auto visit{[&](const NodeRecord* node) {
            inTree[node->index] = true;
            for (const EdgeRecord* edge : node->outEdges) {
                const NodeRecord* target{edge->other(node)};
                if (!inTree[target->index]) {
                    candidates.push({edge->weight, target, edge});
                }
            }
        }};

        visit(start);
        while (!candidates.empty() && tree.size() < mLargestNodeIndex) {
            auto [weight, target, edge]{candidates.top()};
            candidates.pop();
            if (inTree[target->index]) continue;
            tree.emplace_back(edge);
            visit(target);
        }

        return tree;
    }

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsDijkstra(std::size_t source) const {
        const NodeRecord* startNode{getNode(source)};
        if (!startNode) throw std::out_of_range("node does not exist");
        if (!isWeighted) throw std::out_of_range("graph must be weighted");
        if (std::ranges::any_of(mEdgesMaster, [](auto edge) { return edge.weight < 0; })) {
            throw std::domain_error("all edges must have non-negative weights");
        }

        std::vector<Weight> distance(mLargestNodeIndex + 1, INF);
        std::vector<const NodeRecord*> previous(mLargestNodeIndex + 1, nullptr);
        distance[source] = 0;

        std::priority_queue<DistanceToNode, std::vector<DistanceToNode>, DistanceToNode> pq;
        pq.push({0, startNode});

        while (!pq.empty()) {
            auto [currDistance, curr]{pq.top()};
            pq.pop();

            if (currDistance > distance[curr->index]) continue; // skip if entry is stale in priority queue

            for (const EdgeRecord* edge : curr->outEdges) {
                const NodeRecord* neighbor{edge->other(curr)};
                Weight newDistance{distance[curr->index] + edge->weight};
                if (distance[neighbor->index] > newDistance) {
                    distance[neighbor->index] = newDistance;
                    previous[neighbor->index] = curr;
                    pq.push({newDistance, neighbor});
                }
            }
        }

        std::vector<std::vector<std::size_t>> pathsFromSource;

        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            std::vector<std::size_t> path;
            if (distance[i] != INF) { // if unreachable leave the path empty
                for (const NodeRecord* node{getNode(i)}; node; node = previous[node->index])
                    path.push_back(node->index);
                std::ranges::reverse(path);
            }
            pathsFromSource.push_back(std::move(path));
        }

        return pathsFromSource;
    }

    void printEdges() const {
        for (const EdgeRecord& edge : mEdgesMaster) {
            std::cout << edge.from->index << ' ' << edge.to->index << '\n';
        }
    }

    void printAdjacencyList() const {
        std::cout << "Adjacency List:\n";
        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            std::cout << "Node " << i << " adjacent nodes:";
            auto node{getNode(i)};
            for (EdgeRecord* outEdge : node->outEdges) {
                NodeRecord* outNode{outEdge->other(node)};
                std::cout << " " << outNode->index;
            }

            std::cout << "\n";
        }
    }

    void printIncidenceMatrix() const {
        buildIncidenceMatrix();

        std::cout << "Incidence Matrix:\n";
        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
                auto c{mIncidenceMatrix[i][j]};
                std::cout << (c == Connection::Mutual ? 1 : static_cast<int>(c)) << " ";
            }
            std::cout << "\n";
        }
    }

    void printAdjacencyMatrix() const {
        buildAdjacencyMatrix();

        std::cout << "Adjacency Matrix:\n";
        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            for (std::size_t j{0}; j < mLargestNodeIndex + 1; ++j) {
                std::cout << mAdjacencyMatrix[i][j] << " ";
            }
            std::cout << "\n";
        }
    }

    void printDFS(std::size_t startIndex) const {
        std::cout << "DFS traversal from node " << startIndex << ":";
        for (auto index : getDFS(startIndex)) {
            std::cout << " " << index;
        }
        std::cout << "\n";
    }

    void printBFS(std::size_t startIndex) const {
        std::cout << "BFS traversal from node " << startIndex << ":";
        for (auto index : getBFS(startIndex)) {
            std::cout << " " << index;
        }
        std::cout << "\n";
    }
};
