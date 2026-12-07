/* 
Gadalean David, gdim2533, 521/1, Graph.cpp
Graph class implementation, Lab 1: basics + undirected graph
*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <queue>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include "Graph.h"

const Graph::NodeRecord* Graph::getNode(std::size_t index) const {
    if (index < mNodesMaster.size()) return &mNodesMaster[index];
    return nullptr;
}

void Graph::buildIncidenceMatrix() const {
    if (mHasIncidenceMatrix) return;

    mIncidenceMatrix.assign(mNodesMaster.size(), std::vector(mEdgesMaster.size(), Connection::Disconnected));

    for (const EdgeRecord& edge : mEdgesMaster) {
        mIncidenceMatrix[edge.from->index][edge.index] = isDirected ? Connection::Out : Connection::Mutual;
        mIncidenceMatrix[edge.to->index][edge.index] = isDirected ? Connection::In : Connection::Mutual;
    }

    mHasIncidenceMatrix = true;
}

void Graph::buildAdjacencyMatrix() const {
    if (mHasAdjacencyMatrix) return;

    mAdjacencyMatrix.assign(mNodesMaster.size(), std::vector<Weight>(mNodesMaster.size(), 0));

    for (const EdgeRecord& edge : mEdgesMaster) {
        mAdjacencyMatrix[edge.from->index][edge.to->index] = edge.weight;
        if (!isDirected) mAdjacencyMatrix[edge.to->index][edge.from->index] = edge.weight;
    }

    mHasAdjacencyMatrix = true;
}

void Graph::dfsHelper(const NodeRecord* node, std::vector<bool>& visited, std::vector<std::size_t>& dfsOrder) {
    visited[node->index] = true;
    dfsOrder.push_back(node->index);
    for (const EdgeRecord* outEdge : node->outEdges) {
        const NodeRecord* nextNode{outEdge->other(node)};
        if (!visited[nextNode->index]) {
            dfsHelper(nextNode, visited, dfsOrder);
        }
    }
}



std::vector<std::size_t> Graph::bfsHelper(std::size_t startIndex, std::size_t k) const {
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

std::size_t Graph::getDegreeHelper(std::size_t index, Connection mode) const {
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



Graph::ParsedGraph Graph::parseFile(const std::string& filename) {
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

Graph::Graph(ParsedGraph&& parsed) : isDirected{parsed.isDirected}, isWeighted{parsed.isWeighted},
                                     mNodesMaster{std::move(parsed.nodes)}, mEdgesMaster{std::move(parsed.edges)} {}

Graph::Graph(const std::string& filename) : Graph(parseFile(filename)) {}

std::vector<std::size_t> Graph::getIsolatedNodes() const {
    buildIncidenceMatrix();

    std::vector<std::size_t> isolatedNodes;
    for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
        if (std::ranges::all_of(mIncidenceMatrix[i], [](Connection c) { return c == Connection::Disconnected; })) {
            isolatedNodes.push_back(i);
        }
    }
    return isolatedNodes;
}

std::vector<std::size_t> Graph::getEndpoints() const {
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

std::size_t Graph::getDegree(std::size_t index) const {
    return getDegreeHelper(index, Connection::Mutual);
}

std::size_t Graph::getInDegree(std::size_t index) const {
    return getDegreeHelper(index, Connection::In);
}

std::size_t Graph::getOutDegree(std::size_t index) const {
    return getDegreeHelper(index, Connection::Out);
}

std::vector<std::size_t> Graph::getDFS(std::size_t startIndex) const {
    const NodeRecord* startNode{getNode(startIndex)};
    if (!startNode) return {};

    std::vector<bool> visited(mNodesMaster.size(), false);
    std::vector<std::size_t> dfsOrder;
    dfsHelper(startNode, visited, dfsOrder);

    return dfsOrder;
}


std::vector<std::size_t> Graph::getBFS(std::size_t startIndex) const {
    return bfsHelper(startIndex);
}


void Graph::printEdges() const {
    for (const EdgeRecord& edge : mEdgesMaster) {
        std::cout << edge.from->index << ' ' << edge.to->index;
        if (isWeighted) std::cout << ' ' << edge.weight;
        std::cout << '\n';
    }
}

void Graph::printAdjacencyList() const {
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

void Graph::printIncidenceMatrix() const {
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

void Graph::printAdjacencyMatrix() const {
    buildAdjacencyMatrix();

    std::cout << "Adjacency Matrix:\n";
    for (std::size_t i{0}; i < mNodesMaster.size(); ++i) {
        for (std::size_t j{0}; j < mNodesMaster.size(); ++j) {
            std::cout << mAdjacencyMatrix[i][j] << " ";
        }
        std::cout << "\n";
    }
}

void Graph::printDFS(std::size_t startIndex) const {
    std::cout << "DFS traversal from node " << startIndex << ":";
    for (auto index : getDFS(startIndex)) {
        std::cout << " " << index;
    }
    std::cout << "\n";
}

void Graph::printBFS(std::size_t startIndex) const {
    std::cout << "BFS traversal from node " << startIndex << ":";
    for (auto index : getBFS(startIndex)) {
        std::cout << " " << index;
    }
    std::cout << "\n";
}
