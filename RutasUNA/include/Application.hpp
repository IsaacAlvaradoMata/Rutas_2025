#pragma once

#include "DataManager.hpp"
#include "RouteGraph.hpp"
#include "StationBST.hpp"

#include <string>
#include <vector>

class Application {
public:
    Application();
    void run();

private:
    StationBST stationTree;
    RouteGraph routeGraph;
    DataManager dataManager;
    std::vector<RouteSegment> routeSegments;
    std::vector<RouteClosure> closures;

    void loadData();
    void persistData() const;
    void showMenu() const;
    void listStationsFlow() const;
    void addStationFlow();
    void removeStationFlow();
    void addRouteFlow();
    void toggleClosureFlow();
    void bfsFlow() const;
    void dfsFlow() const;
    void dijkstraFlow() const;
    void floydFlow() const;
    void mstFlow() const;
    void exportTraversalFlow() const;

    static void printStations(const std::vector<Station>& stations, const std::string& title);
    static void printPath(const RouteGraph::PathResult& result, const std::string& algorithm);
    int readInt(const std::string& prompt) const;
    double readDouble(const std::string& prompt) const;
    std::string readLine(const std::string& prompt) const;
    void appendRouteSegment(int fromId, int toId, double weight);
    void updateClosureState(int fromId, int toId, bool closed);
};
