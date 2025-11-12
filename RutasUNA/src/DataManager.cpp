#include "DataManager.hpp"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

DataManager::DataManager(std::filesystem::path baseDir) : baseDirectory(std::move(baseDir)) {
    std::filesystem::create_directories(baseDirectory);
}

std::vector<Station> DataManager::loadStations() const {
    std::vector<Station> stations;
    std::ifstream input(stationsFilePath());
    if (!input.is_open()) {
        return stations;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        char delimiter = line.find('|') != std::string::npos ? '|' : ',';
        auto tokens = split(line, delimiter);
        if (tokens.size() < 2) {
            continue;
        }
        Station station;
        station.id = std::stoi(tokens[0]);
        station.name = tokens[1];

        if (tokens.size() >= 5) {
            // id, name, route, x, y
            station.route = tokens[2];
            station.posX = std::stod(tokens[3]);
            station.posY = std::stod(tokens[4]);
        } else if (tokens.size() == 4 && delimiter == ',') {
            // id, name, x, y
            station.posX = std::stod(tokens[2]);
            station.posY = std::stod(tokens[3]);
        } else if (tokens.size() == 3) {
            station.route = tokens[2];
        }

        stations.push_back(station);
    }
    return stations;
}

std::vector<RouteSegment> DataManager::loadRoutes() const {
    std::vector<RouteSegment> routes;
    std::ifstream input(routesFilePath());
    if (!input.is_open()) {
        return routes;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        char delimiter = line.find('|') != std::string::npos ? '|' : ',';
        auto tokens = split(line, delimiter);
        if (tokens.size() < 3) {
            continue;
        }
        RouteSegment segment;
        segment.fromId = std::stoi(tokens[0]);
        segment.toId = std::stoi(tokens[1]);
        segment.weight = std::stod(tokens[2]);
        if (tokens.size() >= 4) {
            segment.closed = tokens[3] == "closed";
        }
        routes.push_back(segment);
    }
    return routes;
}

std::vector<RouteClosure> DataManager::loadClosures() const {
    std::vector<RouteClosure> closures;
    std::ifstream input(closuresFilePath());
    if (!input.is_open()) {
        return closures;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        auto tokens = split(line, '|');
        if (tokens.size() < 2) {
            continue;
        }
        RouteClosure closure;
        closure.fromId = std::stoi(tokens[0]);
        closure.toId = std::stoi(tokens[1]);
        closures.push_back(closure);
    }
    return closures;
}

void DataManager::saveStations(const std::vector<Station>& stations) const {
    std::ofstream output(stationsFilePath(), std::ios::trunc);
    for (const auto& station : stations) {
        output << station.id << ',' << station.name << ',' << station.route << ',' << station.posX << ',' << station.posY << '\n';
    }
}

void DataManager::saveRoutes(const std::vector<RouteSegment>& routes) const {
    std::ofstream output(routesFilePath(), std::ios::trunc);
    for (const auto& segment : routes) {
        output << segment.fromId << ',' << segment.toId << ',' << segment.weight << '\n';
    }
}

void DataManager::saveClosures(const std::vector<RouteClosure>& closures) const {
    std::ofstream output(closuresFilePath(), std::ios::trunc);
    for (const auto& closure : closures) {
        output << closure.fromId << '|' << closure.toId << '\n';
    }
}

void DataManager::appendReport(const std::string& reportLine) const {
    std::ofstream output(reportsFilePath(), std::ios::app);
    output << reportLine << '\n';
}

void DataManager::exportTraversal(const std::vector<Station>& traversal, const std::string& fileName) const {
    std::ofstream output(resolve(fileName), std::ios::trunc);
    for (const auto& station : traversal) {
        output << station.id << '|' << station.name << '|' << station.route << '|' << station.posX << '|' << station.posY << '\n';
    }
}

void DataManager::appendTraversalReport(const std::string& traversalName, const std::vector<Station>& traversal) const {
    std::ofstream output(resolve("recorridos_rutas.txt"), std::ios::app);
    if (!output.is_open()) {
        return;
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    output << '[' << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S") << "] "
           << traversalName << ": ";
    for (size_t i = 0; i < traversal.size(); ++i) {
        output << traversal[i].id << '-' << traversal[i].name;
        if (i + 1 < traversal.size()) {
            output << " -> ";
        }
    }
    if (traversal.empty()) {
        output << "(sin estaciones)";
    }
    output << '\n';
}

void DataManager::appendGraphAlgorithmReport(const std::string& algorithmName, const std::vector<std::string>& order) const {
    std::ofstream output(reportsFilePath(), std::ios::app);
    if (!output.is_open()) {
        return;
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    output << '[' << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S") << "] "
           << algorithmName << ": ";
    if (order.empty()) {
        output << "(sin estaciones)";
    } else {
        for (size_t i = 0; i < order.size(); ++i) {
            output << order[i];
            if (i + 1 < order.size()) {
                output << " -> ";
            }
        }
    }
    output << '\n';
}

std::filesystem::path DataManager::stationsFilePath() const {
    return resolve("estaciones.txt");
}

std::filesystem::path DataManager::routesFilePath() const {
    return resolve("rutas.txt");
}

std::filesystem::path DataManager::closuresFilePath() const {
    return resolve("cierres.txt");
}

std::filesystem::path DataManager::reportsFilePath() const {
    return resolve("reportes.txt");
}

std::filesystem::path DataManager::resolve(const std::string& fileName) const {
    return baseDirectory / fileName;
}

std::vector<std::string> DataManager::split(const std::string& text, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream stream(text);
    std::string segment;
    while (std::getline(stream, segment, delimiter)) {
        tokens.push_back(segment);
    }
    return tokens;
}
