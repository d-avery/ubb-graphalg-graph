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
#include <unordered_map>
#include <stdexcept>

class Graph {
    struct Node {
        std::size_t index{};
        std::vector<Node*> adjacentNodes{};
        Node(std::size_t index) : index{index} {}
    };

    struct Edge {
        Node* from{nullptr};
        Node* to{nullptr};
        std::size_t index{};
        int weight{1};
        //int direction{0};
        std::vector<bool> incidence{};

        Edge(Node* from, Node* to) : from{from}, to{to} {
            static std::size_t currIndex{0};
            index = currIndex++;
        }
    };

    bool isDirected{false};
    size_t mLargestIndex{0};
    std::vector<Node*> mNodesMaster{};
    std::vector<Edge> mEdges{};
    std::unordered_map<std::size_t, Node*> mNodeLookup{};

    // adjacency lists are contained in nodes
    bool mHasAdjacencyList{false};

    std::vector<std::vector<int>> mIncidenceMatrix{};
    bool mHasIncidenceMatrix{false};

    std::vector<std::vector<int>> mAdjacencyMatrix{};
    bool mHasAdjacencyMatrix{false};

    Node* getNode(std::size_t index) {
        auto it{mNodeLookup.find(index)};
        if (it != mNodeLookup.end()) return it->second;
        return nullptr;
    }

    Node* addNode(std::size_t index) {
        if (Node* existingNode = getNode(index)) return existingNode;

        Node* newNode = new Node{index};
        mNodesMaster.push_back(newNode);
        mNodeLookup[index] = newNode;

        return newNode;
    }

    static void dfsHelper(const Node* node, std::vector<bool>& visited) {
        visited[node->index] = true;
        std::cout << node->index << " ";

        for (Node* adjacentNode : node->adjacentNodes) {
            if (!visited[adjacentNode->index]) {
                dfsHelper(adjacentNode, visited);
            }
        }
    }

    std::size_t getDegreeHelper(std::size_t index, int mode) {
        if (mode == 2 && isDirected) throw std::domain_error("graph is directed, use getInDegree() or getOutDegree()");
        if (mode != 2 && !isDirected) throw std::domain_error("graph is undirected, use getDegree()");
        if (!mHasIncidenceMatrix) buildIncidenceMatrix();

        std::size_t degree{0};

        for (std::size_t j{0}; j < mEdges.size(); ++j) {
            if (mIncidenceMatrix[index][j] == mode) ++degree;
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
            mEdges.emplace_back(a, b);

            mLargestIndex = std::max(mLargestIndex, indexA);
            mLargestIndex = std::max(mLargestIndex, indexB);
        }

        for (std::size_t i{0}; i < mLargestIndex; ++i) {
            if (!getNode(i)) addNode(i);
        }
    }

    ~Graph() {
        for (auto* node : mNodesMaster) delete node;
    }

    void buildAdjacencyList() {
        for (const Edge& edge : mEdges) {
            edge.from->adjacentNodes.push_back(edge.to);
            edge.to->adjacentNodes.push_back(edge.from);
        }
        mHasAdjacencyList = true;
    }

    void buildIncidenceMatrix() {
        std::vector newIncidenceMatrix(mLargestIndex + 1, std::vector<int>(mEdges.size(), 0));

        for (const Edge& edge : mEdges) {
            newIncidenceMatrix.at(edge.from->index).at(edge.index) = isDirected ? -1 : 2;
            newIncidenceMatrix.at(edge.to->index).at(edge.index) = isDirected ? 1 : 2;
        }

        mIncidenceMatrix = newIncidenceMatrix;

        mHasIncidenceMatrix = true;
    }

    void buildAdjacencyMatrix() {
        std::vector newAdjacencyMatrix(mLargestIndex + 1, std::vector<int>(mLargestIndex + 1, 0));

        for (const Edge& edge : mEdges) {
            newAdjacencyMatrix[edge.from->index][edge.to->index] = edge.weight;
        }

        mAdjacencyMatrix = newAdjacencyMatrix;
        mHasAdjacencyMatrix = true;
    }



    std::vector<Node*> getIsolatedNodes() { // with adjacency matrix >:((((
        if (!mHasAdjacencyMatrix) buildAdjacencyMatrix();

        std::vector<Node*> isolatedNodes;

        for (std::size_t i{0}; i < mLargestIndex + 1; ++i) {
            bool connectedNode{false};
            for (std::size_t j{0}; j < mLargestIndex + 1; ++j) {
                if (mAdjacencyMatrix[i][j]) {
                    connectedNode = true;
                }
            }
            if (!connectedNode) isolatedNodes.push_back(getNode(i));
        }

        return isolatedNodes;
    }

    std::vector<Node*> getEndpoints() {
        if (!mHasIncidenceMatrix) buildIncidenceMatrix();

        std::vector<Node*> endpoints;

        for (std::size_t i{0}; i < mLargestIndex + 1; ++i) {
            std::size_t connectedEdges{0};
            for (std::size_t j{0}; j < mEdges.size(); ++j) {
                if (mIncidenceMatrix[i][j]) ++connectedEdges;
            }
            if (connectedEdges == 1) endpoints.push_back(getNode(i));
        }

        return endpoints;
    }

    std::size_t getDegree(std::size_t index) {
        return getDegreeHelper(index, 2);
    }

    std::size_t getInDegree(std::size_t index) {
        return getDegreeHelper(index, 1);
    }

    std::size_t getOutDegree(std::size_t index) {
        return getDegreeHelper(index, -1);
    }

    void dfs(std::size_t startIndex) {
        Node* startNode{getNode(startIndex)};
        if (!startNode) return;

        if (!mHasAdjacencyList) buildAdjacencyList();

        std::vector<bool> visited(mLargestIndex + 1, false);

        std::cout << "DFS traversal from node " << startIndex << ":\n";
        dfsHelper(startNode, visited);
        std::cout << "\n";
    }

    void bfs(std::size_t startIndex) {
        Node* startNode{getNode(startIndex)};
        if (!startNode) return;

        if (!mHasAdjacencyList) buildAdjacencyList();

        std::vector<bool> visited(mLargestIndex + 1, false);
        std::queue<Node*> q;

        visited[startNode->index] = true;
        q.push(startNode);

        std::cout << "BFS traversal from node " << startIndex << ":\n";
        while (!q.empty()) {
            Node* current{q.front()};
            q.pop();

            std::cout << current->index << " ";

            for (Node* adjacentNode : current->adjacentNodes) {
                if (!visited[adjacentNode->index]) {
                    visited[adjacentNode->index] = true;
                    q.push(adjacentNode);
                }
            }
        }
        std::cout << "\n";
    }

    void printEdges() const {
        for (const Edge& edge : mEdges) {
            std::cout << edge.from->index << ' ' << edge.to->index << '\n';
        }
    }

    void printAdjacencyList() {
        if (!mHasAdjacencyList) buildAdjacencyList();

        std::cout << "Adjacency List:\n";
        for (const Node* node : mNodesMaster) {
            std::cout << "Node " << node->index << " adjacent nodes:";
            for (const Node* adjacentNode : node->adjacentNodes) {
                std::cout << " " << adjacentNode->index;
            }
            std::cout << "\n";
        }
    }

    void printIncidenceMatrix() {
        if (!mHasIncidenceMatrix) buildIncidenceMatrix();

        std::cout << "Incidence Matrix:\n";
        for (std::size_t i{0}; i < mLargestIndex + 1; ++i) {
            for (std::size_t j{0}; j < mEdges.size(); ++j) {
                std::cout << mIncidenceMatrix[i][j] << " ";
            }
            std::cout << "\n";
        }
    }

    void printAdjacencyMatrix() {
        if (!mHasAdjacencyMatrix) buildAdjacencyMatrix();

        std::cout << "Adjacency Matrix:\n";
        for (std::size_t i{0}; i < mLargestIndex + 1; ++i) {
            for (std::size_t j{0}; j < mLargestIndex + 1; ++j) {
                std::cout << mAdjacencyMatrix[i][j] << " ";
            }
            std::cout << "\n";
        }
    }
};
