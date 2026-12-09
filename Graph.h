/* Gădălean David, gdim2533, 521/1
Graph.h
*/

#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include <deque>
#include <cassert>
#include <limits>
#include <optional>
#include <stack>

class Graph {
    struct EdgeRecord; // forward declaration
public:
    using Weight = long long;
    static constexpr auto INF{std::numeric_limits<Weight>::max()};

    ///
    /// PUBLIC METHODS==================================================================
    /// LAB 1 START

    explicit Graph(const std::string& filename);

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    [[nodiscard]] std::vector<std::size_t> getIsolatedNodes() const;

    [[nodiscard]] std::vector<std::size_t> getEndpoints() const;

    [[nodiscard]] std::size_t getDegree(std::size_t index) const;

    [[nodiscard]] std::vector<std::size_t> getDFS(std::size_t startIndex) const;

    [[nodiscard]] std::vector<std::size_t> getBFS(std::size_t startIndex) const;

    void printEdges() const;

    void printAdjacencyList() const;

    void printIncidenceMatrix() const;

    void printAdjacencyMatrix() const;

    void printDFS(std::size_t startIndex) const;

    void printBFS(std::size_t startIndex) const;

    /// LAB 1 END
    /// PUBLIC METHODS==================================================================
    /// LAB 2 START

    [[nodiscard]] std::size_t getInDegree(std::size_t index) const;

    [[nodiscard]] std::size_t getOutDegree(std::size_t index) const;

    [[nodiscard]] std::vector<std::size_t> getKthOrderNeighbors(std::size_t startIndex, std::size_t k) const;

    // if graph is directed, checks weak connectivity
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] bool hasCycle() const;

    [[nodiscard]] std::vector<std::size_t> getTopologicalOrder() const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getTarjanStrongConnect() const;

    /// LAB 2 END
    /// PUBLIC METHODS==================================================================
    /// LAB 3 START

    [[nodiscard]] Graph getMSTKruskal() const;

    [[nodiscard]] Graph getMSTPrim() const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsDijkstra(std::size_t source) const;

    [[nodiscard]] std::vector<std::vector<std::size_t>> getShortestPathsBellmanFord(std::size_t source) const;

    [[nodiscard]] std::vector<std::vector<std::vector<std::size_t>>> getAllPairsShortestPathsJohnson() const;

    [[nodiscard]] std::vector<std::vector<Weight>> getDistanceMatrixRoyFloydWarshall() const;

    [[nodiscard]] Weight getPathLength(const std::vector<std::size_t>& path) const;

    [[nodiscard]] Weight getPathLength(std::size_t node, const std::vector<std::size_t>& path) const;

    /// LAB 3 END
    /// PUBLIC METHODS==================================================================
    /// LAB 4 START

    [[nodiscard]] bool isTree() const;

    [[nodiscard]] std::vector<std::size_t> getParentArray() const;

    [[nodiscard]] std::vector<std::size_t> getLeaves() const; // "House of Leaves" -> looks inside -> can't leaves

    [[nodiscard]] std::size_t getHeight() const;

    [[nodiscard]] std::vector<std::size_t> getPreorder() const;

    // if not binary tree, gets first child's subtree, the node, then the other subtrees
    [[nodiscard]] std::vector<std::size_t> getInorder() const;

    [[nodiscard]] std::vector<std::size_t> getPostorder() const;

    [[nodiscard]] std::size_t getDiameter() const;

    [[nodiscard]] std::vector<std::size_t> getCenter() const;

    [[nodiscard]] std::vector<std::size_t> getPruferCode() const;

    [[nodiscard]] static Graph getTreeFromPruferCode(const std::vector<std::size_t>& pruferCode);

    // minimum spanning forest
    [[nodiscard]] Graph getMSTBoruvka() const;
private:
    static constexpr auto SENTINEL{std::numeric_limits<std::size_t>::max()};
    //static constexpr std::size_t ROOT{0};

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

    const bool mIsDirected{false};
    const bool mIsWeighted{false};
    mutable std::optional<bool> mIsConnected{std::nullopt};
    mutable std::optional<bool> mHasCycle{std::nullopt};
    mutable std::optional<bool> mIsTree{std::nullopt};
    mutable std::size_t mTreeRoot{SENTINEL};
    const std::vector<NodeRecord> mNodesMaster{};
    const std::deque<EdgeRecord> mEdgesMaster{};

    enum class Connection : int {
        Disconnected = 0,
        Out          = -1,
        In           = 1,
        Mutual       = 2
    };

    mutable std::vector<std::size_t> mDepthArray{};
    mutable std::vector<std::size_t> mParentArray{};
    mutable bool mHasParentAndDepthArrays{false};


    mutable std::vector<std::vector<Connection>> mIncidenceMatrix{};
    mutable bool mHasIncidenceMatrix{false};

    mutable std::vector<std::vector<Weight>> mAdjacencyMatrix{};
    mutable bool mHasAdjacencyMatrix{false};

    ///
    /// PRIVATE HELPERS=================================================================
    /// LAB 1 START

    const NodeRecord* getNode(std::size_t index) const;

    struct ParsedGraph {
        bool isDirected{false};
        bool isWeighted{false};
        std::vector<NodeRecord> nodes{};
        std::deque<EdgeRecord> edges{};
    };

    static ParsedGraph parseFile(const std::string& filename);

    explicit Graph(ParsedGraph&& parsed);

    static void addEdge(ParsedGraph& parsed, std::size_t from, std::size_t to, Weight weight);

    // makes new graph with the same nodes and flags containing only the given edges of this graph
    Graph buildSubgraph(const std::vector<const EdgeRecord*>& edges) const;

    void requireDirected(const char* operation) const;

    void requireUndirected(const char* operation) const;

    void requireWeighted(const char* operation) const;

    void buildIncidenceMatrix() const;

    void buildAdjacencyMatrix() const;

    static void dfsHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsOrder);

    // k = 0: return bfs traversal of full graph from startIndex
    // k > 0: return k-th order neighbors from startIndex
    std::vector<std::size_t> bfsHelper(std::size_t startIndex, std::size_t k = 0) const;

    std::size_t getDegreeHelper(std::size_t index, Connection mode) const;

    /// LAB 1 END
    /// PRIVATE HELPERS=================================================================
    /// LAB 2 START

    // direction-ignoring DFS traversal for checking connectivity (weak connectivity for directed graphs)
    static void dfsWeakHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsWeakOrder);

    // only for directed graphs

    enum class NodeVisitStatus {
        Unvisited,
        InProgress,
        Done
    };

    static bool dfsCycleHelper(const NodeRecord* node, std::vector<NodeVisitStatus>& marks, std::vector<std::size_t>& finishOrder);

    static void dfsSCCHelper(const NodeRecord* currNode, std::vector<std::vector<std::size_t>>& components,
                             std::stack<std::size_t>& stack, std::vector<char>& onStack, std::size_t& time,
                             std::vector<std::size_t>& nodeEntryTime, std::vector<std::size_t>& nodeLowEntryTime); // and a partridge in a pear tree

    void requireConnected(const char* operation) const;

    /// LAB 2 END
    /// PRIVATE HELPERS=================================================================
    /// LAB 3 START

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

    std::vector<std::vector<std::size_t>> buildPathsFromPrevious(const std::vector<Weight>& distance, const std::vector<const NodeRecord*>& previous) const;

    std::vector<std::vector<std::size_t>> dijkstraHelper(std::size_t source, const std::vector<Weight>* customWeights = nullptr) const;

    /// LAB 3 END
    /// PRIVATE HELPERS=================================================================
    /// LAB 4 START

    // only for undirected graphs
    static bool dfsUndirectedCycleHelper(const NodeRecord* node, const EdgeRecord* cameBy, std::vector<char>& visited);

    void requireTree(const char* operation) const;

    std::size_t getTreeRoot() const;

    // direction-ignoring BFS (so it works on directed trees too); unreached nodes keep SENTINEL
    void treeBfs(std::size_t source, std::vector<std::size_t>& dist, std::vector<std::size_t>* parent = nullptr) const;

    void buildParentAndDepthArrays() const;

    static void preorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order);

    static void inorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order);

    static void postorderHelper(const NodeRecord* node, const NodeRecord* parent, std::vector<std::size_t>& order);
};