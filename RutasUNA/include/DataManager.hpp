#pragma once

#include "Station.hpp"

#include <filesystem>
#include <string>
#include <vector>

struct RouteSegment {
    int fromId{};
    int toId{};
    double weight{};
    bool closed{};
};

struct RouteClosure {
    int fromId{};
    int toId{};
};

class DataManager {
public:
    explicit DataManager(std::filesystem::path baseDirectory);

    std::vector<Station> loadStations() const;
    std::vector<RouteSegment> loadRoutes() const;
    std::vector<RouteClosure> loadClosures() const;
    void saveStations(const std::vector<Station>& stations) const;
    void saveRoutes(const std::vector<RouteSegment>& routes) const;
    void saveClosures(const std::vector<RouteClosure>& closures) const;
    void appendReport(const std::string& reportLine) const;
    void exportTraversal(const std::vector<Station>& traversal, const std::string& fileName) const;
    void appendTraversalReport(const std::string& traversalName, const std::vector<Station>& traversal) const;
    void appendGraphAlgorithmReport(const std::string& algorithmName, const std::vector<std::string>& order) const;

    std::filesystem::path stationsFilePath() const;
    std::filesystem::path routesFilePath() const;
    std::filesystem::path closuresFilePath() const;
    std::filesystem::path reportsFilePath() const;

private:
    std::filesystem::path baseDirectory;

    std::filesystem::path resolve(const std::string& fileName) const;
    static std::vector<std::string> split(const std::string& text, char delimiter);
};
