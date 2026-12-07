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

    const NodeRecord* getNode(std::size_t index) const;

    void buildIncidenceMatrix() const;

    void buildAdjacencyMatrix() const;

    static void dfsHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsOrder);

    // direction-ignoring DFS traversal for checking connectivity (weak connectivity for directed graphs)
    static void dfsWeakHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsWeakOrder);

    // only for directed graphs
    static bool dfsCycleHelper(const NodeRecord* node, std::vector<NodeVisitStatus>& marks, std::vector<std::size_t>& finishOrder);

    static void dfsSCCHelper(const NodeRecord* currNode, std::vector<std::vector<std::size_t>>& components,
                             std::stack<std::size_t>& stack, std::vector<char>& onStack, std::size_t& time,
                             std::vector<std::size_t>& nodeEntryTime, std::vector<std::size_t>& nodeLowEntryTime); // and a partridge in a pear tree

    // k = 0: return bfs traversal of full graph from startIndex
    // k > 0: return k-th order neighbors from startIndex
    std::vector<std::size_t> bfsHelper(std::size_t startIndex, std::size_t k = 0) const;

    std::size_t getDegreeHelper(std::size_t index, Connection mode) const;

    std::vector<std::vector<std::size_t>> buildPathsFromPrevious(const std::vector<Weight>& distance, const std::vector<const NodeRecord*>& previous) const;

    std::vector<std::vector<std::size_t>> dijkstraHelper(std::size_t source, const std::vector<Weight>* customWeights = nullptr) const;

    static ParsedGraph parseFile(const std::string& filename);

    explicit Graph(ParsedGraph&& parsed);

public:
    // this is public, for returning by getters. internal edge (with pointers to nodes) now called EdgeRecord
    struct Edge {
        std::size_t from;
        std::size_t to;
        Weight weight;

        explicit Edge(const EdgeRecord* edgeRecord)
            : from{edgeRecord->from->index}, to{edgeRecord->to->index}, weight{edgeRecord->weight} {}
    };

    explicit Graph(const std::string& filename);

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    [[nodiscard]] std::vector<std::size_t> getIsolatedNodes() const;

    [[nodiscard]] std::vector<std::size_t> getEndpoints() const;

    [[nodiscard]] std::size_t getDegree(std::size_t index) const;

    [[nodiscard]] std::size_t getInDegree(std::size_t index) const;

    [[nodiscard]] std::size_t getOutDegree(std::size_t index) const;

    [[nodiscard]] std::vector<std::size_t> getDFS(std::size_t startIndex) const;

    // if graph is directed, checks weak connectivity
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] bool hasCycle() const;

    [[nodiscard]] std::vector<std::size_t> getTopologicalOrder() const;

    [[nodiscard]] std::vector<std::size_t> getBFS(std::size_t startIndex) const;

    [[nodiscard]] std::vector<std::size_t> getKthOrderNeighbors(std::size_t startIndex, std::size_t k) const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getTarjanStrongConnect() const;

    [[nodiscard]] std::vector<Edge> getMSTKruskal() const;

    [[nodiscard]] std::vector<Edge> getMSTPrim() const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsDijkstra(std::size_t source) const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsBellmanFord(std::size_t source) const;

    [[nodiscard]] std::vector<std::vector<std::vector<std::size_t>>> getAllPairsShortestPathsJohnson() const;

    [[nodiscard]] std::vector<std::vector<Weight>> getDistanceMatrixRoyFloydWarshall() const;

    [[nodiscard]] Weight getPathLength(const std::vector<std::size_t>& path) const;

    [[nodiscard]] Weight getPathLength(std::size_t node, const std::vector<std::size_t>& path) const;

    void printEdges() const;

    void printAdjacencyList() const;

    void printIncidenceMatrix() const;

    void printAdjacencyMatrix() const;

    void printDFS(std::size_t startIndex) const;

    void printBFS(std::size_t startIndex) const;
};
