/* 
Gadalean David, gdim2533, 521/1, GraphLab3Impl.cpp
Graph class implementation, Lab 3: weighted graphs + MSTs + shortest paths
*/
#include <queue>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <iterator>
#include "UnionFind.h"
#include "Graph.h"

std::vector<std::vector<std::size_t>> Graph::buildPathsFromPrevious(const std::vector<Weight>& distance, const std::vector<const NodeRecord*>& previous) const {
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

std::vector<std::vector<std::size_t>> Graph::dijkstraHelper(std::size_t source, const std::vector<Weight>* customWeights) const {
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

std::vector<Graph::Edge> Graph::getMSTKruskal() const {
    if (!isConnected() || isDirected || !isWeighted)
        throw std::domain_error(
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

std::vector<Graph::Edge> Graph::getMSTPrim() const {
    if (!isConnected() || isDirected || !isWeighted)
        throw std::domain_error(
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

std::vector<std::vector<std::size_t>> Graph::getShortestPathsDijkstra(std::size_t source) const {
    const NodeRecord* startNode{getNode(source)};
    if (!startNode) throw std::out_of_range("node does not exist");
    if (!isWeighted) throw std::domain_error("graph must be weighted");
    if (std::ranges::any_of(mEdgesMaster, [](const EdgeRecord& edge) { return edge.weight < 0; })) {
        throw std::domain_error("all edges must have non-negative weights");
    }

    return dijkstraHelper(source);
}

std::vector<std::vector<std::size_t>> Graph::getShortestPathsBellmanFord(std::size_t source) const {
    const NodeRecord* startNode{getNode(source)};
    if (!startNode) throw std::out_of_range("node does not exist");
    if (!isDirected || !isWeighted)
        throw std::domain_error(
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

std::vector<std::vector<std::vector<std::size_t>>> Graph::getAllPairsShortestPathsJohnson() const {
    if (!isDirected || !isWeighted)
        throw std::domain_error(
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

std::vector<std::vector<Graph::Weight>> Graph::getDistanceMatrixRoyFloydWarshall() const {
    if (!isDirected || !isWeighted)
        throw std::domain_error(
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

Graph::Weight Graph::getPathLength(const std::vector<std::size_t>& path) const {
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

Graph::Weight Graph::getPathLength(std::size_t node, const std::vector<std::size_t>& path) const {
    if (!getNode(node)) throw std::out_of_range("node does not exist");
    if (path.empty()) return INF;
    if (path.front() != node && path.back() != node) {
        throw std::domain_error("path does not start or end at the specified node");
    }

    return getPathLength(path);
}
