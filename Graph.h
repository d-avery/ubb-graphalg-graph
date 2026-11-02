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

class Graph {
    struct Edge;

    struct Node {
        std::size_t index{};
        std::vector<Edge*> outEdges{};
        std::vector<Edge*> inEdges{};
        Node(std::size_t index) : index{index} {}
    };

    struct Edge {
        Node* from{nullptr};
        Node* to{nullptr};
        std::size_t index{};
        int weight{1};

        Edge(Node* from, Node* to, std::size_t index) : from{from}, to{to}, index{index} {}

        Node* other(const Node* node) const {
            assert(node == from || node == to);
            return node == from ? to : from;
        }
    };

    enum Connection {
        Disconnected = 0,
        Out = -1,
        In = 1,
        Mutual = 2
    };

    bool isDirected{false};
    size_t mLargestNodeIndex{0};
    std::deque<Node> mNodesMaster{};
    std::deque<Edge> mEdgesMaster{};
    std::unordered_map<std::size_t, Node*> mNodeLookup{};

    // adjacency list is now represented by storing in- and out-edges for each node
    // so it works with directed graphs and allows for easy edge data member access!!!
    // no need for mHasAdjacencyList, it is built in the constructor. if THAT fails we've got bigger problems

    mutable std::vector<std::vector<Connection>> mIncidenceMatrix{};
    mutable bool mHasIncidenceMatrix{false};

    mutable std::vector<std::vector<int>> mAdjacencyMatrix{};
    mutable bool mHasAdjacencyMatrix{false};

    Node* getNode(std::size_t index) {
        auto it{mNodeLookup.find(index)};
        if (it != mNodeLookup.end()) return it->second;
        return nullptr;
    }

    const Node* getNode(std::size_t index) const {
        auto it{mNodeLookup.find(index)};
        if (it != mNodeLookup.end()) return it->second;
        return nullptr;
    }

    Node* addNode(std::size_t index) {
        if (Node* existingNode = getNode(index)) return existingNode;

        mNodesMaster.emplace_back(index);
        mNodeLookup[index] = &mNodesMaster.back();

        return &mNodesMaster.back();
    }

    void buildIncidenceMatrix() const {
        if (mHasIncidenceMatrix) return;

        mIncidenceMatrix.assign(mLargestNodeIndex + 1, std::vector(mEdgesMaster.size(), Disconnected));

        for (const Edge& edge : mEdgesMaster) {
            mIncidenceMatrix.at(edge.from->index).at(edge.index) = isDirected ? Out : Mutual;
            mIncidenceMatrix.at(edge.to->index).at(edge.index) = isDirected ? In : Mutual;
        }

        mHasIncidenceMatrix = true;
    }

    void buildAdjacencyMatrix() const {
        if (mHasAdjacencyMatrix) return;

        mAdjacencyMatrix.assign(mLargestNodeIndex + 1, std::vector(mLargestNodeIndex + 1, 0));

        for (const Edge& edge : mEdgesMaster) {
            mAdjacencyMatrix.at(edge.from->index).at(edge.to->index) = edge.weight;
            if (!isDirected) mAdjacencyMatrix.at(edge.to->index).at(edge.from->index) = edge.weight;
        }

        mHasAdjacencyMatrix = true;
    }

    static void dfsHelper(const Node* node, std::vector<bool>& visited) {
        visited[node->index] = true;
        std::cout << node->index << " ";

        for (Edge* outEdge : node->outEdges) {
            Node* nextNode{outEdge->other(node)};
            if (!visited[nextNode->index]) {
                dfsHelper(nextNode, visited);
            }
        }
    }

    std::size_t getDegreeHelper(std::size_t index, Connection mode) const {
        if (mode == Mutual && isDirected) throw std::domain_error("graph is directed, use getInDegree() or getOutDegree()");
        if (mode != Mutual && !isDirected) throw std::domain_error("graph is undirected, use getDegree()");
        if (!mHasIncidenceMatrix) buildIncidenceMatrix();

        std::size_t degree{0};

        for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
            if (mIncidenceMatrix.at(index).at(j) == mode) ++degree;
        }

        return degree;
    }

public:
    Graph(const std::string& filename, bool directed) : isDirected{directed} {
        std::ifstream fin{filename};
        std::size_t indexA, indexB;
        while (fin >> indexA >> indexB) {
            Node* a{addNode(indexA)};
            Node* b{addNode(indexB)};
            mEdgesMaster.emplace_back(a, b, mEdgesMaster.size());

            // WIP edge-based "adjacency list"
            a->outEdges.push_back(&mEdgesMaster.back());
            b->inEdges.push_back(&mEdgesMaster.back());
            if (!directed && a != b) {
                b->outEdges.push_back(&mEdgesMaster.back());
                a->inEdges.push_back(&mEdgesMaster.back());
            }

            mLargestNodeIndex = std::max(mLargestNodeIndex, indexA);
            mLargestNodeIndex = std::max(mLargestNodeIndex, indexB);
        }

        for (std::size_t i{0}; i < mLargestNodeIndex; ++i) {
            addNode(i);
        }
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    std::vector<std::size_t> getIsolatedNodes() const {
        // with adjacency matrix >:((((
        if (!mHasAdjacencyMatrix) buildAdjacencyMatrix();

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

    std::vector<std::size_t> getEndpoints() const {
        if (!mHasIncidenceMatrix) buildIncidenceMatrix();

        std::vector<std::size_t> endpoints;

        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            std::size_t connectedEdges{0};
            for (std::size_t j{0}; j < mEdgesMaster.size(); ++j) {
                if (mIncidenceMatrix[i][j] != Disconnected) ++connectedEdges;
            }
            if (connectedEdges == 1) endpoints.push_back(i);
        }

        return endpoints;
    }

    std::size_t getDegree(std::size_t index) const {
        return getDegreeHelper(index, Mutual);
    }

    std::size_t getInDegree(std::size_t index) const {
        return getDegreeHelper(index, In);
    }

    std::size_t getOutDegree(std::size_t index) const {
        return getDegreeHelper(index, Out);
    }

    void dfs(std::size_t startIndex) const {
        const Node* startNode{getNode(startIndex)};
        if (!startNode) return;

        std::vector<bool> visited(mLargestNodeIndex + 1, false);

        std::cout << "DFS traversal from node " << startIndex << ":\n";
        dfsHelper(startNode, visited);
        std::cout << "\n";
    }

    // WIP (This shit sucks)
    std::vector<std::size_t> bfs(std::size_t startIndex, std::size_t k = 0) const {
        const Node* startNode{getNode(startIndex)};
        if (!startNode) return {};

        std::vector visited(mLargestNodeIndex + 1, false);
        std::queue<const Node*> q;

        visited[startNode->index] = true;
        q.push(startNode);

        std::vector<std::size_t> result;
        std::size_t order{1};
        while (!q.empty()) {
            const Node* current{q.front()};
            q.pop();

            for (Edge* outEdge : current->outEdges) {
                Node* nextNode{outEdge->other(current)};
                if (!visited[nextNode->index]) {
                    visited[nextNode->index] = true;
                    q.push(nextNode);
                    if (k <= 0 || order == k) result.push_back(nextNode->index);
                }
            }

            ++order;
        }
        return result;
    }

    void printEdges() const {
        for (const Edge& edge : mEdgesMaster) {
            std::cout << edge.from->index << ' ' << edge.to->index << '\n';
        }
    }

    void printAdjacencyList() const {
        std::cout << "Adjacency List:\n";
        for (std::size_t i{0}; i < mLargestNodeIndex + 1; ++i) {
            std::cout << "Node " << i << " adjacent nodes:";
            auto node{getNode(i)};
            for (Edge* outEdge : node->outEdges) {
                Node* outNode{outEdge->other(node)};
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
                std::cout << mIncidenceMatrix[i][j] << " ";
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
};
