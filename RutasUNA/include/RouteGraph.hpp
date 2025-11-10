#pragma once

#include <functional>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

struct RouteEdge {
    int from{};
    int to{};
    double weight{};
    bool closed{};
};

class RouteGraph {
public:
    struct PathResult {
        std::vector<int> path;
        double cost{};
        bool reachable{};
    };

    struct FloydResult {
        std::vector<std::vector<double>> costMatrix;
        std::vector<std::vector<int>> nextMatrix;
        std::vector<int> stationIndex;
    };

    void addStation(int id);
    void removeStation(int id);
    void addConnection(int from, int to, double weight, bool closed = false);
    void updateWeight(int from, int to, double weight);
    void setConnectionClosed(int from, int to, bool closed);
    bool hasStation(int id) const;
    std::vector<int> getStations() const;
    std::vector<int> bfs(int start) const;
    std::vector<int> dfs(int start) const;
    PathResult dijkstra(int source, int target) const;
    FloydResult floydWarshall() const;
    PathResult floydShortestPath(int source, int target) const;
    std::vector<RouteEdge> minimumSpanningTreeKruskal() const;
    std::vector<RouteEdge> minimumSpanningTreePrim(int start) const;
    std::vector<RouteEdge> getAllEdges() const;

private:
    struct Connection {
        int to;
        double weight;
        bool closed;
    };

    std::unordered_map<int, std::vector<Connection>> adjacency;

    void ensureStationExists(int id);
    void addDirectedConnection(int from, int to, double weight, bool closed);
    void setDirectedConnectionClosed(int from, int to, bool closed);
    void updateDirectedWeight(int from, int to, double weight);
    std::vector<int> traverseGraph(int start, bool breadthFirst) const;
};
