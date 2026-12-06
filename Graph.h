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
#include <stdexcept>
#include <cassert>
#include <limits>
#include <stack>
#include <sstream>
#include <ranges>
#include <iterator>
#include <utility>
#include "UnionFind.h"

class Graph {
public:
    using Weight = long long;
    static constexpr auto INF{std::numeric_limits<Weight>::max()};

private:
    struct EdgeRecord; // forward declaration for struct NodeRecord

    static constexpr auto SENTINEL{std::numeric_limits<std::size_t>::max()};

    struct NodeRecord {
        std::size_t index{};
        std::vector<const EdgeRecord*> outEdges{};
        std::vector<const EdgeRecord*> inEdges{};
        NodeRecord(std::size_t index) : index{index} {}
    };

    struct EdgeRecord {
        const NodeRecord* from{nullptr};
        const NodeRecord* to{nullptr};
        std::size_t index{};
        Weight weight{1};

        EdgeRecord(const NodeRecord* from, const NodeRecord* to, std::size_t index, Weight weight)
            : from{from}, to{to}, index{index}, weight{weight} {}

        const NodeRecord* other(const NodeRecord* node) const {
            assert(node == from || node == to);
            return node == from ? to : from;
        }
    };

    struct ParsedGraph {
        bool isDirected{false};
        bool isWeighted{false};
        std::vector<NodeRecord> nodes{};
        std::deque<EdgeRecord> edges{};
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

    const bool isDirected{false};
    const bool isWeighted{false};
    const std::vector<NodeRecord> mNodesMaster{};
    const std::deque<EdgeRecord> mEdgesMaster{};

    // adjacency list is now represented by storing in- and out-edges for each node
    // so it works with directed graphs and allows for easy edge data member access!!!
    // no need for mHasAdjacencyList, it is built in the constructor. if THAT fails we've got bigger problems

    mutable std::vector<std::vector<Connection>> mIncidenceMatrix{};
    mutable bool mHasIncidenceMatrix{false};

    mutable std::vector<std::vector<Weight>> mAdjacencyMatrix{};
    mutable bool mHasAdjacencyMatrix{false};

    const NodeRecord* getNode(std::size_t index) const {
        if (index < mNodesMaster.size()) return &mNodesMaster[index];
        return nullptr;
    }

    void buildIncidenceMatrix() const {
        if (mHasIncidenceMatrix) return;

        mIncidenceMatrix.assign(mNodesMaster.size(), std::vector(mEdgesMaster.size(), Connection::Disconnected));

        for (const EdgeRecord& edge : mEdgesMaster) {
            mIncidenceMatrix[edge.from->index][edge.index] = isDirected ? Connection::Out : Connection::Mutual;
            mIncidenceMatrix[edge.to->index][edge.index] = isDirected ? Connection::In : Connection::Mutual;
        }

        mHasIncidenceMatrix = true;
    }

    void buildAdjacencyMatrix() const {
        if (mHasAdjacencyMatrix) return;

        mAdjacencyMatrix.assign(mNodesMaster.size(), std::vector<Weight>(mNodesMaster.size(), 0));

        for (const EdgeRecord& edge : mEdgesMaster) {
            mAdjacencyMatrix[edge.from->index][edge.to->index] = edge.weight;
            if (!isDirected) mAdjacencyMatrix[edge.to->index][edge.from->index] = edge.weight;
        }

        mHasAdjacencyMatrix = true;
    }

    static void dfsHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsOrder) {
        visited[node->index] = true;
        dfsOrder.push_back(node->index);
        for (const EdgeRecord* outEdge : node->outEdges) {
            const NodeRecord* nextNode{outEdge->other(node)};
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
            for (const EdgeRecord* edge : *list) {
                const NodeRecord* nextNode{edge->other(node)};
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
            else if (marks[nextNode->index] == NodeVisitStatus::Unvisited)
                cycle |= dfsCycleHelper(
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
        for (const EdgeRecord* outEdge : currNode->outEdges) {
            const NodeRecord* nextNode{outEdge->other(currNode)};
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

        std::vector dist(mNodesMaster.size(), SENTINEL);
        dist[startNode->index] = 0;
        std::queue<const NodeRecord*> q;

        q.push(startNode);

        std::vector<std::size_t> result;
        if (k == 0) result.push_back(startIndex);
        while (!q.empty()) {
            const NodeRecord* current{q.front()};
            q.pop();
            if (k != 0 && dist[current->index] >= k) break;

            for (const EdgeRecord* outEdge : current->outEdges) {
                const NodeRecord* nextNode{outEdge->other(current)};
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
        if (mode == Connection::Mutual && isDirected)
            throw std::domain_error(
                "graph is directed, use getInDegree() or getOutDegree()");
        if (mode != Connection::Mutual && !isDirected) throw std::domain_error("graph is undirected, use getDegree()");
        buildIncidenceMatrix();

        std::size_t degree{0};

        for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
            if (mIncidenceMatrix.at(index)[j] == mode) ++degree;
        }

        return degree;
    }

    std::vector<std::vector<std::size_t>> buildPathsFromPrevious(
        const std::vector<Weight>& distance,
        const std::vector<const NodeRecord*>& previous) const {
        std::vector<std::vector<std::size_t>> paths;
        paths.reserve(mNodesMaster.size());

        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
            std::vector<std::size_t> path;
            if (distance[i] != INF) {
                // if unreachable leave the path empty
                for (const NodeRecord* node{getNode(i)}; node; node = previous[node->index])
                    path.push_back(node->index);
                std::ranges::reverse(path);
            }
            paths.push_back(std::move(path));
        }

        return paths;
    }

    std::vector<std::vector<std::size_t>> dijkstraHelper(
        std::size_t source,
        const std::vector<Weight>* customWeights = nullptr) const {
        const NodeRecord* startNode{getNode(source)};
        std::vector<Weight> distance(mNodesMaster.size(), INF);
        std::vector<const NodeRecord*> previous(mNodesMaster.size(), nullptr);
        distance[source] = 0;

        std::priority_queue<DistanceToNode, std::vector<DistanceToNode>, DistanceToNode> pq;
        pq.push({0, startNode});

        while (!pq.empty()) {
            auto [currDistance, curr]{pq.top()};
            pq.pop();

            if (currDistance > distance[curr->index]) continue; // skip if entry is stale in priority queue

            for (const EdgeRecord* edge : curr->outEdges) {
                const NodeRecord* neighbor{edge->other(curr)};
                Weight edgeWeight{customWeights ? (*customWeights)[edge->index] : edge->weight};
                Weight newDistance{distance[curr->index] + edgeWeight};
                if (distance[neighbor->index] > newDistance) {
                    distance[neighbor->index] = newDistance;
                    previous[neighbor->index] = curr;
                    pq.push({newDistance, neighbor});
                }
            }
        }

        return buildPathsFromPrevious(distance, previous);
    }

    static ParsedGraph parseFile(const std::string& filename) {
        std::ifstream fin{filename};
        if (!fin) throw std::runtime_error("can't open " + filename);

        ParsedGraph parsed;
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
            parsed.isDirected = direction == "directed";
            parsed.isWeighted = weighting == "weighted";
        }

        if (!readLine(line)) throw std::runtime_error(filename + ": missing node count");
        long long nodeCount{0};
        {
            std::istringstream in{line};
            std::string extra;
            if (!(in >> nodeCount) || (in >> extra) || nodeCount < 1) fail("expected a positive node count");
        }
        parsed.nodes.reserve(static_cast<std::size_t>(nodeCount));
        for (long long i{0}; i < nodeCount; ++i) parsed.nodes.emplace_back(static_cast<std::size_t>(i));

        // edges: "from to weight" (weighted) or "from to" (unweighted, every weight is 1)
        while (readLine(line)) {
            std::istringstream in{line};
            long long from{0}, to{0};
            Weight weight{1};
            std::string extra;
            if (!(in >> from >> to) || (parsed.isWeighted && !(in >> weight)) || (in >> extra))
                fail(parsed.isWeighted ? "expected \"from to weight\"" : "expected \"from to\"");
            if (from < 0 || to < 0 || from >= nodeCount || to >= nodeCount)
                fail("node labels must be between 0 and N-1");

            NodeRecord& a{parsed.nodes[static_cast<std::size_t>(from)]};
            NodeRecord& b{parsed.nodes[static_cast<std::size_t>(to)]};
            parsed.edges.emplace_back(&a, &b, parsed.edges.size(), weight);

            a.outEdges.push_back(&parsed.edges.back());
            b.inEdges.push_back(&parsed.edges.back());
            if (!parsed.isDirected && from != to) {
                b.outEdges.push_back(&parsed.edges.back());
                a.inEdges.push_back(&parsed.edges.back());
            }
        }

        return parsed;
    }

    explicit Graph(ParsedGraph&& parsed)
        : isDirected{parsed.isDirected}, isWeighted{parsed.isWeighted},
          mNodesMaster{std::move(parsed.nodes)}, mEdgesMaster{std::move(parsed.edges)} {}

public:
    // this is public, for returning by getters. internal edge (with pointers to nodes) now called EdgeRecord
    struct Edge {
        std::size_t from;
        std::size_t to;
        Weight weight;

        explicit Edge(const EdgeRecord* edgeRecord)
            : from{edgeRecord->from->index}, to{edgeRecord->to->index}, weight{edgeRecord->weight} {}
    };

    explicit Graph(const std::string& filename) : Graph(parseFile(filename)) {}

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    [[nodiscard]] std::vector<std::size_t> getIsolatedNodes() const {
        buildIncidenceMatrix();

        std::vector<std::size_t> isolatedNodes;
        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
            if (std::ranges::all_of(mIncidenceMatrix[i], [](Connection c) { return c == Connection::Disconnected; })) {
                isolatedNodes.push_back(i);
            }
        }
        return isolatedNodes;
    }

    [[nodiscard]] std::vector<std::size_t> getEndpoints() const {
        buildIncidenceMatrix();
        std::vector<std::size_t> endpoints;

        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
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

        std::vector<bool> visited(mNodesMaster.size(), false);
        std::vector<std::size_t> dfsOrder;
        dfsHelper(startNode, visited, dfsOrder);

        return dfsOrder;
    }

    // if graph is directed, checks weak connectivity
    [[nodiscard]] bool isConnected() const {
        std::vector<bool> visited(mNodesMaster.size(), false);
        std::vector<std::size_t> dfsWeakOrder;
        dfsWeakHelper(getNode(0), visited, dfsWeakOrder);
        return dfsWeakOrder.size() == mNodesMaster.size();
    }

    [[nodiscard]] bool hasCycle() const {
        if (!isDirected) throw std::domain_error("graph is undirected, hasCycle() works for directed graphs");
        if (!isConnected()) throw std::domain_error("graph is disconnected, hasCycle() works for connected graphs");

        std::vector marks(mNodesMaster.size(), NodeVisitStatus::Unvisited);
        std::vector<std::size_t> order;

        for (const NodeRecord& node : mNodesMaster) {
            if (marks[node.index] == NodeVisitStatus::Unvisited && dfsCycleHelper(&node, marks, order)) return true;
        }

        return false;
    }

    [[nodiscard]] std::vector<std::size_t> getTopologicalOrder() const {
        if (!isDirected)
            throw
                std::domain_error("graph is undirected, getTopologicalOrder() works for directed graphs");

        std::vector marks(mNodesMaster.size(), NodeVisitStatus::Unvisited);
        std::vector<std::size_t> order;

        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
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
        if (!isDirected) throw std::domain_error(
            "graph is undirected, getTarjanStrongConnect() works for directed graphs");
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

    [[nodiscard]] std::vector<Edge> getMSTKruskal() const {
        if (!isConnected() || isDirected || !isWeighted) throw std::domain_error(
            "MST functions work only with connected, undirected and weighted graphs");
        std::vector<const EdgeRecord*> sortedEdges;
        std::ranges::transform(mEdgesMaster, std::back_inserter(sortedEdges),
                               [](const EdgeRecord& edge) { return &edge; });
        std::ranges::sort(sortedEdges, [](const EdgeRecord* edgeA, const EdgeRecord* edgeB) {
            return edgeA->weight < edgeB->weight;
        });

        UnionFind sets{mNodesMaster.size()};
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
        if (!isConnected() || isDirected || !isWeighted) throw std::domain_error(
            "MST functions work only with connected, undirected and weighted graphs");
        const NodeRecord* start{getNode(0)};
        std::vector<char> inTree(mNodesMaster.size(), false);
        std::vector<Edge> tree;
        std::priority_queue<EdgeCandidate, std::vector<EdgeCandidate>, EdgeCandidate> candidates;

        auto visit{
            [&](const NodeRecord* node) {
                inTree[node->index] = true;
                for (const EdgeRecord* edge : node->outEdges) {
                    const NodeRecord* target{edge->other(node)};
                    if (!inTree[target->index]) {
                        candidates.push({edge->weight, target, edge});
                    }
                }
            }
        };

        visit(start);
        while (!candidates.empty() && tree.size() < mNodesMaster.size() - 1) {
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
        if (!isWeighted) throw std::domain_error("graph must be weighted");
        if (std::ranges::any_of(mEdgesMaster, [](const EdgeRecord& edge) { return edge.weight < 0; })) {
            throw std::domain_error("all edges must have non-negative weights");
        }

        return dijkstraHelper(source);
    }

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsBellmanFord(std::size_t source) const {
        const NodeRecord* startNode{getNode(source)};
        if (!startNode) throw std::out_of_range("node does not exist");
        if (!isDirected || !isWeighted) throw std::domain_error(
            "Bellman-Ford works only with directed and weighted graphs");

        const std::size_t nodeCount{mNodesMaster.size()};
        std::vector<Weight> distance(nodeCount, INF);
        std::vector<const NodeRecord*> previous(nodeCount, nullptr);
        distance[source] = 0;

        for (std::size_t i{0}; i + 1 < nodeCount; ++i) {
            bool updated{false};
            for (const EdgeRecord& edge : mEdgesMaster) {
                const std::size_t u{edge.from->index};
                const std::size_t v{edge.to->index};
                if (distance[u] != INF && distance[v] > distance[u] + edge.weight) {
                    distance[v] = distance[u] + edge.weight;
                    previous[v] = edge.from;
                    updated = true;
                }
            }
            if (!updated) break;
        }

        for (const EdgeRecord& edge : mEdgesMaster) {
            const std::size_t u{edge.from->index};
            const std::size_t v{edge.to->index};
            if (distance[u] != INF && distance[v] > distance[u] + edge.weight) {
                throw std::domain_error("graph contains a negative cycle reachable from source");
            }
        }

        return buildPathsFromPrevious(distance, previous);
    }

    [[nodiscard]] std::vector<std::vector<std::vector<std::size_t>>> getAllPairsShortestPathsJohnson() const {
        if (!isDirected || !isWeighted) throw std::domain_error(
            "Johnson's algorithm works only with directed and weighted graphs");

        const std::size_t nodeCount{mNodesMaster.size()};
        const std::size_t virtualSource{nodeCount};

        // Run Bellman-Ford from virtual node q connected to every vertex with a 0-weight edge
        std::vector<Weight> h(nodeCount + 1, INF);
        h[virtualSource] = 0;

        for (std::size_t i{0}; i < nodeCount; ++i) {
            bool updated{false};
            if (i == 0) {
                for (std::size_t v{0}; v < nodeCount; ++v) {
                    if (h[v] > 0) {
                        h[v] = 0;
                        updated = true;
                    }
                }
            }
            for (const EdgeRecord& edge : mEdgesMaster) {
                const std::size_t u{edge.from->index};
                const std::size_t v{edge.to->index};
                if (h[u] != INF && h[v] > h[u] + edge.weight) {
                    h[v] = h[u] + edge.weight;
                    updated = true;
                }
            }
            if (!updated) break;
        }

        for (const EdgeRecord& edge : mEdgesMaster) {
            const std::size_t u{edge.from->index};
            const std::size_t v{edge.to->index};
            if (h[u] != INF && h[v] > h[u] + edge.weight) {
                throw std::domain_error("graph contains a negative-weight cycle");
            }
        }

        // reweight edges
        std::vector<Weight> reweightedEdges(mEdgesMaster.size());
        for (const EdgeRecord& edge : mEdgesMaster) {
            reweightedEdges[edge.index] = edge.weight + h[edge.from->index] - h[edge.to->index];
        }

        // dijkstra from every node on reweighted graph
        std::vector<std::vector<std::vector<std::size_t>>> allPaths;
        allPaths.reserve(nodeCount);
        for (std::size_t source{0}; source < nodeCount; ++source) {
            allPaths.push_back(dijkstraHelper(source, &reweightedEdges));
        }

        return allPaths;
    }

    [[nodiscard]] std::vector<std::vector<Weight>> getDistanceMatrixRoyFloydWarshall() const {
        if (!isDirected || !isWeighted) throw std::domain_error(
            "Roy-Floyd-Warshall works only with directed and weighted graphs");

        const std::size_t nodeCount{mNodesMaster.size()};
        std::vector<std::vector<Weight>> dist(nodeCount, std::vector<Weight>(nodeCount, INF));

        for (std::size_t i{0}; i < nodeCount; ++i) {
            dist[i][i] = 0;
        }

        for (const EdgeRecord& edge : mEdgesMaster) {
            const std::size_t u{edge.from->index};
            const std::size_t v{edge.to->index};
            dist[u][v] = std::min(dist[u][v], edge.weight);
        }

        for (std::size_t k{0}; k < nodeCount; ++k) {
            for (std::size_t i{0}; i < nodeCount; ++i) {
                if (dist[i][k] == INF) continue;
                for (std::size_t j{0}; j < nodeCount; ++j) {
                    if (dist[k][j] == INF) continue;
                    if (dist[i][j] > dist[i][k] + dist[k][j]) {
                        dist[i][j] = dist[i][k] + dist[k][j];
                    }
                }
            }
        }

        for (std::size_t i{0}; i < nodeCount; ++i) {
            if (dist[i][i] < 0) {
                throw std::domain_error("graph contains a negative-weight cycle");
            }
        }

        return dist;
    }

    [[nodiscard]] Weight getPathLength(const std::vector<std::size_t>& path) const {
        if (path.empty()) return INF;

        Weight totalLength{0};
        for (std::size_t i{0}; i + 1 < path.size(); ++i) {
            const NodeRecord* curr{getNode(path[i])};
            const NodeRecord* next{getNode(path[i + 1])};
            if (!curr || !next) throw std::out_of_range("node in path does not exist");

            Weight minEdgeWeight{INF};
            for (const EdgeRecord* edge : curr->outEdges) {
                if (edge->other(curr) == next) {
                    minEdgeWeight = std::min(minEdgeWeight, edge->weight);
                }
            }

            if (minEdgeWeight == INF) {
                throw std::domain_error("invalid path: no edge between consecutive nodes");
            }
            totalLength += minEdgeWeight;
        }

        return totalLength;
    }

    [[nodiscard]] Weight getPathLength(std::size_t node, const std::vector<std::size_t>& path) const {
        if (!getNode(node)) throw std::out_of_range("node does not exist");
        if (path.empty()) return INF;
        if (path.front() != node && path.back() != node) {
            throw std::domain_error("path does not start or end at the specified node");
        }

        return getPathLength(path);
    }

    void printEdges() const {
        for (const EdgeRecord& edge : mEdgesMaster) {
            std::cout << edge.from->index << ' ' << edge.to->index;
            if (isWeighted) std::cout << ' ' << edge.weight;
            std::cout << '\n';
        }
    }

    void printAdjacencyList() const {
        std::cout << "Adjacency List:\n";
        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
            std::cout << "Node " << i << " adjacent nodes:";
            auto node{getNode(i)};
            for (const EdgeRecord* outEdge : node->outEdges) {
                const NodeRecord* outNode{outEdge->other(node)};
                std::cout << " " << outNode->index;
                if (isWeighted) std::cout << "(" << outEdge->weight << ")";
            }

            std::cout << "\n";
        }
    }

    void printIncidenceMatrix() const {
        buildIncidenceMatrix();

        std::cout << "Incidence Matrix:\n";
        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
            for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
                const Connection c{mIncidenceMatrix[i][j]};
                const Weight w{isWeighted ? mEdgesMaster[j].weight : 1};
                std::cout << (c == Connection::Mutual ? w : static_cast<Weight>(c) * w) << " ";
            }
            std::cout << "\n";
        }
    }

    void printAdjacencyMatrix() const {
        buildAdjacencyMatrix();

        std::cout << "Adjacency Matrix:\n";
        for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
            for (std::size_t j{0}; j < mNodesMaster.size(); ++j) {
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