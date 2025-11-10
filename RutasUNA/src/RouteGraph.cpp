#include "RouteGraph.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace {
constexpr double kInfinity = std::numeric_limits<double>::infinity();
}

void RouteGraph::addStation(int id) {
    ensureStationExists(id);
}

void RouteGraph::removeStation(int id) {
    adjacency.erase(id);
    for (auto& [station, connections] : adjacency) {
        connections.erase(
            std::remove_if(connections.begin(), connections.end(),
                           [id](const Connection& conn) { return conn.to == id; }),
            connections.end());
    }
}

void RouteGraph::addConnection(int from, int to, double weight, bool closed) {
    ensureStationExists(from);
    ensureStationExists(to);
    addDirectedConnection(from, to, weight, closed);
    addDirectedConnection(to, from, weight, closed);
}

void RouteGraph::updateWeight(int from, int to, double weight) {
    updateDirectedWeight(from, to, weight);
    updateDirectedWeight(to, from, weight);
}

void RouteGraph::setConnectionClosed(int from, int to, bool closed) {
    setDirectedConnectionClosed(from, to, closed);
    setDirectedConnectionClosed(to, from, closed);
}

bool RouteGraph::hasStation(int id) const {
    return adjacency.find(id) != adjacency.end();
}

std::vector<int> RouteGraph::getStations() const {
    std::vector<int> ids;
    ids.reserve(adjacency.size());
    for (const auto& pair : adjacency) {
        ids.push_back(pair.first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<int> RouteGraph::bfs(int start) const {
    return traverseGraph(start, true);
}

std::vector<int> RouteGraph::dfs(int start) const {
    return traverseGraph(start, false);
}

RouteGraph::PathResult RouteGraph::dijkstra(int source, int target) const {
    PathResult result;
    if (!hasStation(source) || !hasStation(target)) {
        return result;
    }
    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> prev;
    for (const auto& [station, _] : adjacency) {
        dist[station] = kInfinity;
    }
    dist[source] = 0.0;
    using QueueNode = std::pair<double, int>;
    auto cmp = [](const QueueNode& lhs, const QueueNode& rhs) { return lhs.first > rhs.first; };
    std::priority_queue<QueueNode, std::vector<QueueNode>, decltype(cmp)> pq(cmp);
    pq.emplace(0.0, source);

    while (!pq.empty()) {
        auto [currentDist, station] = pq.top();
        pq.pop();
        if (currentDist > dist[station]) {
            continue;
        }
        if (station == target) {
            break;
        }
        for (const auto& connection : adjacency.at(station)) {
            if (connection.closed) {
                continue;
            }
            double tentative = currentDist + connection.weight;
            if (tentative < dist[connection.to]) {
                dist[connection.to] = tentative;
                prev[connection.to] = station;
                pq.emplace(tentative, connection.to);
            }
        }
    }

    if (dist[target] == kInfinity) {
        return result;
    }
    result.reachable = true;
    result.cost = dist[target];
    int current = target;
    std::vector<int> path;
    while (current != source) {
        path.push_back(current);
        current = prev[current];
    }
    path.push_back(source);
    std::reverse(path.begin(), path.end());
    result.path = std::move(path);
    return result;
}

RouteGraph::FloydResult RouteGraph::floydWarshall() const {
    FloydResult result;
    result.stationIndex = getStations();
    const size_t n = result.stationIndex.size();
    result.costMatrix.assign(n, std::vector<double>(n, kInfinity));
    result.nextMatrix.assign(n, std::vector<int>(n, -1));
    if (n == 0) {
        return result;
    }
    std::unordered_map<int, size_t> indexMap;
    for (size_t i = 0; i < n; ++i) {
        indexMap[result.stationIndex[i]] = i;
        result.costMatrix[i][i] = 0.0;
        result.nextMatrix[i][i] = static_cast<int>(i);
    }
    for (const auto& [from, connections] : adjacency) {
        size_t i = indexMap[from];
        for (const auto& conn : connections) {
            if (conn.closed) {
                continue;
            }
            size_t j = indexMap[conn.to];
            if (conn.weight < result.costMatrix[i][j]) {
                result.costMatrix[i][j] = conn.weight;
                result.nextMatrix[i][j] = static_cast<int>(j);
            }
        }
    }
    for (size_t k = 0; k < n; ++k) {
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j) {
                if (result.costMatrix[i][k] == kInfinity || result.costMatrix[k][j] == kInfinity) {
                    continue;
                }
                double candidate = result.costMatrix[i][k] + result.costMatrix[k][j];
                if (candidate < result.costMatrix[i][j]) {
                    result.costMatrix[i][j] = candidate;
                    result.nextMatrix[i][j] = result.nextMatrix[i][k];
                }
            }
        }
    }
    return result;
}

RouteGraph::PathResult RouteGraph::floydShortestPath(int source, int target) const {
    PathResult result;
    if (!hasStation(source) || !hasStation(target)) {
        return result;
    }
    FloydResult floyd = floydWarshall();
    auto itSource = std::find(floyd.stationIndex.begin(), floyd.stationIndex.end(), source);
    auto itTarget = std::find(floyd.stationIndex.begin(), floyd.stationIndex.end(), target);
    if (itSource == floyd.stationIndex.end() || itTarget == floyd.stationIndex.end()) {
        return result;
    }
    const size_t i = static_cast<size_t>(std::distance(floyd.stationIndex.begin(), itSource));
    const size_t j = static_cast<size_t>(std::distance(floyd.stationIndex.begin(), itTarget));
    if (floyd.costMatrix[i][j] == kInfinity) {
        return result;
    }
    result.reachable = true;
    result.cost = floyd.costMatrix[i][j];
    std::vector<int> path;
    size_t current = i;
    while (current != j) {
        path.push_back(floyd.stationIndex[current]);
        int nextIndex = floyd.nextMatrix[current][j];
        if (nextIndex < 0) {
            result.reachable = false;
            result.path.clear();
            result.cost = 0.0;
            return result;
        }
        current = static_cast<size_t>(nextIndex);
    }
    path.push_back(floyd.stationIndex[j]);
    result.path = std::move(path);
    return result;
}

std::vector<RouteEdge> RouteGraph::minimumSpanningTreeKruskal() const {
    struct DisjointSet {
        std::unordered_map<int, int> parent;
        std::unordered_map<int, int> rank;

        int find(int x) {
            if (parent[x] != x) {
                parent[x] = find(parent[x]);
            }
            return parent[x];
        }

        void unite(int x, int y) {
            x = find(x);
            y = find(y);
            if (x == y) {
                return;
            }
            if (rank[x] < rank[y]) {
                parent[x] = y;
            } else if (rank[x] > rank[y]) {
                parent[y] = x;
            } else {
                parent[y] = x;
                ++rank[x];
            }
        }
    };

    std::vector<RouteEdge> edges = getAllEdges();
    std::sort(edges.begin(), edges.end(), [](const RouteEdge& a, const RouteEdge& b) {
        return a.weight < b.weight;
    });
    DisjointSet ds;
    for (const auto& id : getStations()) {
        ds.parent[id] = id;
        ds.rank[id] = 0;
    }
    std::vector<RouteEdge> mst;
    for (const auto& edge : edges) {
        if (edge.closed) {
            continue;
        }
        if (ds.find(edge.from) != ds.find(edge.to)) {
            ds.unite(edge.from, edge.to);
            mst.push_back(edge);
        }
    }
    return mst;
}

std::vector<RouteEdge> RouteGraph::minimumSpanningTreePrim(int start) const {
    std::vector<RouteEdge> mst;
    if (!hasStation(start)) {
        return mst;
    }
    struct QueueEdge {
        double weight;
        int from;
        int to;
    };
    auto cmp = [](const QueueEdge& a, const QueueEdge& b) { return a.weight > b.weight; };
    std::priority_queue<QueueEdge, std::vector<QueueEdge>, decltype(cmp)> pq(cmp);
    std::unordered_set<int> visited;
    visited.insert(start);
    for (const auto& conn : adjacency.at(start)) {
        if (!conn.closed) {
            pq.push({conn.weight, start, conn.to});
        }
    }
    while (!pq.empty()) {
        auto edge = pq.top();
        pq.pop();
        if (visited.count(edge.to)) {
            continue;
        }
        visited.insert(edge.to);
        mst.push_back({edge.from, edge.to, edge.weight, false});
        for (const auto& conn : adjacency.at(edge.to)) {
            if (!conn.closed && !visited.count(conn.to)) {
                pq.push({conn.weight, edge.to, conn.to});
            }
        }
    }
    return mst;
}

std::vector<RouteEdge> RouteGraph::getAllEdges() const {
    std::vector<RouteEdge> edges;
    for (const auto& [from, connections] : adjacency) {
        for (const auto& conn : connections) {
            if (from < conn.to) {
                edges.push_back({from, conn.to, conn.weight, conn.closed});
            }
        }
    }
    return edges;
}

void RouteGraph::ensureStationExists(int id) {
    adjacency.try_emplace(id, std::vector<Connection>{});
}

void RouteGraph::addDirectedConnection(int from, int to, double weight, bool closed) {
    auto& connections = adjacency[from];
    auto it = std::find_if(connections.begin(), connections.end(),
                           [to](const Connection& conn) { return conn.to == to; });
    if (it == connections.end()) {
        connections.push_back({to, weight, closed});
    } else {
        it->weight = weight;
        it->closed = closed;
    }
}

void RouteGraph::setDirectedConnectionClosed(int from, int to, bool closed) {
    auto it = adjacency.find(from);
    if (it == adjacency.end()) {
        return;
    }
    for (auto& conn : it->second) {
        if (conn.to == to) {
            conn.closed = closed;
            break;
        }
    }
}

void RouteGraph::updateDirectedWeight(int from, int to, double weight) {
    auto it = adjacency.find(from);
    if (it == adjacency.end()) {
        return;
    }
    for (auto& conn : it->second) {
        if (conn.to == to) {
            conn.weight = weight;
            break;
        }
    }
}

std::vector<int> RouteGraph::traverseGraph(int start, bool breadthFirst) const {
    std::vector<int> order;
    if (!hasStation(start)) {
        return order;
    }
    std::unordered_set<int> visited;
    std::queue<int> bfsQueue;
    std::vector<int> dfsStack;

    if (breadthFirst) {
        bfsQueue.push(start);
        visited.insert(start);
    } else {
        dfsStack.push_back(start);
    }

    while ((breadthFirst && !bfsQueue.empty()) || (!breadthFirst && !dfsStack.empty())) {
        int current;
        if (breadthFirst) {
            current = bfsQueue.front();
            bfsQueue.pop();
        } else {
            current = dfsStack.back();
            dfsStack.pop_back();
            if (visited.count(current)) {
                continue;
            }
        }
        visited.insert(current);
        order.push_back(current);
        for (const auto& conn : adjacency.at(current)) {
            if (conn.closed) {
                continue;
            }
            if (breadthFirst) {
                if (!visited.count(conn.to)) {
                    visited.insert(conn.to);
                    bfsQueue.push(conn.to);
                }
            } else if (!visited.count(conn.to)) {
                dfsStack.push_back(conn.to);
            }
        }
    }
    return order;
}
