#include "Application.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>

Application::Application() : dataManager(std::filesystem::path("data")) {
    loadData();
}

void Application::run() {
    bool running = true;
    while (running) {
        showMenu();
        int option = readInt("Seleccione una opcion: ");
        switch (option) {
            case 1:
                listStationsFlow();
                break;
            case 2:
                addStationFlow();
                break;
            case 3:
                removeStationFlow();
                break;
            case 4:
                addRouteFlow();
                break;
            case 5:
                toggleClosureFlow();
                break;
            case 6:
                bfsFlow();
                break;
            case 7:
                dfsFlow();
                break;
            case 8:
                dijkstraFlow();
                break;
            case 9:
                floydFlow();
                break;
            case 10:
                mstFlow();
                break;
            case 11:
                exportTraversalFlow();
                break;
            case 0:
                persistData();
                std::cout << "Datos guardados. Hasta luego.\n";
                running = false;
                break;
            default:
                std::cout << "Opcion no valida.\n";
                break;
        }
    }
}

void Application::loadData() {
    auto stations = dataManager.loadStations();
    for (const auto& station : stations) {
        stationTree.insert(station);
        routeGraph.addStation(station.id);
    }
    routeSegments = dataManager.loadRoutes();
    for (const auto& segment : routeSegments) {
        routeGraph.addConnection(segment.fromId, segment.toId, segment.weight, segment.closed);
    }
    closures = dataManager.loadClosures();
    for (const auto& closure : closures) {
        routeGraph.setConnectionClosed(closure.fromId, closure.toId, true);
    }
}

void Application::persistData() const {
    dataManager.saveStations(stationTree.traverseInOrder());
    dataManager.saveRoutes(routeSegments);
    dataManager.saveClosures(closures);
}

void Application::showMenu() const {
    std::cout << "\n==== Rutas de Transporte 1.0 ====\n";
    std::cout << "1. Listar estaciones\n";
    std::cout << "2. Registrar estacion\n";
    std::cout << "3. Eliminar estacion\n";
    std::cout << "4. Registrar tramo de ruta\n";
    std::cout << "5. Marcar o abrir cierre de via\n";
    std::cout << "6. Recorrido BFS\n";
    std::cout << "7. Recorrido DFS\n";
    std::cout << "8. Ruta mas corta (Dijkstra)\n";
    std::cout << "9. Ruta mas corta (Floyd-Warshall)\n";
    std::cout << "10. Arbol de expansion minima (Kruskal y Prim)\n";
    std::cout << "11. Exportar recorrido del arbol\n";
    std::cout << "0. Guardar y salir\n";
}

void Application::listStationsFlow() const {
    std::cout << "Seleccione el recorrido: 1) In-order 2) Pre-order 3) Post-order\n";
    int option = readInt("Opcion: ");
    std::vector<Station> traversal;
    switch (option) {
        case 1:
            traversal = stationTree.traverseInOrder();
            printStations(traversal, "Recorrido in-order");
            break;
        case 2:
            traversal = stationTree.traversePreOrder();
            printStations(traversal, "Recorrido pre-order");
            break;
        case 3:
            traversal = stationTree.traversePostOrder();
            printStations(traversal, "Recorrido post-order");
            break;
        default:
            std::cout << "Recorrido no disponible.\n";
            return;
    }
}

void Application::addStationFlow() {
    int id = readInt("ID de la estacion: ");
    if (stationTree.find(id)) {
        std::cout << "La estacion ya existe.\n";
        return;
    }
    std::string name = readLine("Nombre de la estacion: ");
    std::string route = readLine("Nombre de la ruta: ");
    Station station{id, name, route};
    stationTree.insert(station);
    routeGraph.addStation(id);
    std::cout << "Estacion registrada.\n";
}

void Application::removeStationFlow() {
    int id = readInt("ID de la estacion a eliminar: ");
    if (!stationTree.find(id)) {
        std::cout << "La estacion no existe.\n";
        return;
    }
    if (stationTree.remove(id)) {
        routeGraph.removeStation(id);
        routeSegments.erase(
            std::remove_if(routeSegments.begin(), routeSegments.end(),
                           [id](const RouteSegment& segment) { return segment.fromId == id || segment.toId == id; }),
            routeSegments.end());
        closures.erase(
            std::remove_if(closures.begin(), closures.end(),
                           [id](const RouteClosure& closure) { return closure.fromId == id || closure.toId == id; }),
            closures.end());
        std::cout << "Estacion eliminada.\n";
    }
}

void Application::addRouteFlow() {
    int fromId = readInt("Estacion origen: ");
    int toId = readInt("Estacion destino: ");
    double weight = readDouble("Tiempo estimado del tramo: ");
    appendRouteSegment(fromId, toId, weight);
    routeGraph.addConnection(fromId, toId, weight, false);
    std::cout << "Tramo registrado.\n";
}

void Application::toggleClosureFlow() {
    int fromId = readInt("Estacion origen del tramo: ");
    int toId = readInt("Estacion destino del tramo: ");
    std::cout << "Seleccione accion: 1) Cerrar tramo 2) Abrir tramo\n";
    int option = readInt("Opcion: ");
    if (option == 1) {
        updateClosureState(fromId, toId, true);
        std::cout << "Tramo marcado como cerrado.\n";
    } else if (option == 2) {
        updateClosureState(fromId, toId, false);
        std::cout << "Tramo habilitado.\n";
    } else {
        std::cout << "Accion no valida.\n";
    }
}

void Application::bfsFlow() const {
    int start = readInt("Estacion inicial: ");
    auto order = routeGraph.bfs(start);
    if (order.empty()) {
        std::cout << "No se encontro recorrido desde la estacion seleccionada.\n";
        return;
    }
    std::cout << "Recorrido BFS: ";
    for (size_t i = 0; i < order.size(); ++i) {
        std::cout << order[i] << (i + 1 == order.size() ? '\n' : ' ');
    }
}

void Application::dfsFlow() const {
    int start = readInt("Estacion inicial: ");
    auto order = routeGraph.dfs(start);
    if (order.empty()) {
        std::cout << "No se encontro recorrido desde la estacion seleccionada.\n";
        return;
    }
    std::cout << "Recorrido DFS: ";
    for (size_t i = 0; i < order.size(); ++i) {
        std::cout << order[i] << (i + 1 == order.size() ? '\n' : ' ');
    }
}

void Application::dijkstraFlow() const {
    int source = readInt("Estacion origen: ");
    int target = readInt("Estacion destino: ");
    auto result = routeGraph.dijkstra(source, target);
    printPath(result, "Dijkstra");
    if (result.reachable) {
        dataManager.appendReport("Dijkstra|" + std::to_string(source) + "|" + std::to_string(target) + "|" +
                                 std::to_string(result.cost));
    }
}

void Application::floydFlow() const {
    int source = readInt("Estacion origen: ");
    int target = readInt("Estacion destino: ");
    auto result = routeGraph.floydShortestPath(source, target);
    printPath(result, "Floyd-Warshall");
    if (result.reachable) {
        dataManager.appendReport("Floyd|" + std::to_string(source) + "|" + std::to_string(target) + "|" +
                                 std::to_string(result.cost));
    }
}

void Application::mstFlow() const {
    auto kruskalEdges = routeGraph.minimumSpanningTreeKruskal();
    double kruskalCost = std::accumulate(
        kruskalEdges.begin(), kruskalEdges.end(), 0.0,
        [](double sum, const RouteEdge& edge) { return sum + edge.weight; });
    std::cout << "Kruskal (costo total " << kruskalCost << "): ";
    for (const auto& edge : kruskalEdges) {
        std::cout << "(" << edge.from << "-" << edge.to << ") ";
    }
    std::cout << "\n";

    int start = readInt("Estacion inicial para Prim: ");
    auto primEdges = routeGraph.minimumSpanningTreePrim(start);
    double primCost = std::accumulate(
        primEdges.begin(), primEdges.end(), 0.0,
        [](double sum, const RouteEdge& edge) { return sum + edge.weight; });
    std::cout << "Prim (costo total " << primCost << "): ";
    for (const auto& edge : primEdges) {
        std::cout << "(" << edge.from << "-" << edge.to << ") ";
    }
    std::cout << "\n";
}

void Application::exportTraversalFlow() const {
    std::cout << "Seleccione el recorrido a exportar: 1) In-order 2) Pre-order 3) Post-order\n";
    int option = readInt("Opcion: ");
    std::vector<Station> traversal;
    switch (option) {
        case 1:
            traversal = stationTree.traverseInOrder();
            break;
        case 2:
            traversal = stationTree.traversePreOrder();
            break;
        case 3:
            traversal = stationTree.traversePostOrder();
            break;
        default:
            std::cout << "Recorrido no disponible.\n";
            return;
    }
    std::string fileName = readLine("Nombre del archivo (ej. recorridos_rutas.txt): ");
    if (fileName.empty()) {
        fileName = "recorridos_rutas.txt";
    }
    dataManager.exportTraversal(traversal, fileName);
    std::cout << "Recorrido exportado en " << fileName << ".\n";
}

void Application::printStations(const std::vector<Station>& stations, const std::string& title) {
    std::cout << title << " (" << stations.size() << " estaciones)\n";
    for (const auto& station : stations) {
        std::cout << "- ID " << station.id << " | " << station.name << " | Ruta: " << station.route << '\n';
    }
}

void Application::printPath(const RouteGraph::PathResult& result, const std::string& algorithm) {
    if (!result.reachable) {
        std::cout << "No existe ruta disponible segun " << algorithm << ".\n";
        return;
    }
    std::cout << "Ruta (" << algorithm << ") costo " << std::fixed << std::setprecision(2) << result.cost << ": ";
    for (size_t i = 0; i < result.path.size(); ++i) {
        std::cout << result.path[i] << (i + 1 == result.path.size() ? '\n' : ' ');
    }
}

int Application::readInt(const std::string& prompt) const {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return 0;
        }
        try {
            return std::stoi(line);
        } catch (...) {
            std::cout << "Valor no valido, intente de nuevo.\n";
        }
    }
}

double Application::readDouble(const std::string& prompt) const {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return 0.0;
        }
        try {
            return std::stod(line);
        } catch (...) {
            std::cout << "Valor no valido, intente de nuevo.\n";
        }
    }
}

std::string Application::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

void Application::appendRouteSegment(int fromId, int toId, double weight) {
    auto it = std::find_if(routeSegments.begin(), routeSegments.end(), [fromId, toId](const RouteSegment& segment) {
        return (segment.fromId == fromId && segment.toId == toId) ||
               (segment.fromId == toId && segment.toId == fromId);
    });
    if (it == routeSegments.end()) {
        routeSegments.push_back({fromId, toId, weight, false});
    } else {
        it->weight = weight;
        it->closed = false;
    }
}

void Application::updateClosureState(int fromId, int toId, bool closed) {
    routeGraph.setConnectionClosed(fromId, toId, closed);
    for (auto& segment : routeSegments) {
        if ((segment.fromId == fromId && segment.toId == toId) ||
            (segment.fromId == toId && segment.toId == fromId)) {
            segment.closed = closed;
        }
    }
    if (closed) {
        auto it = std::find_if(closures.begin(), closures.end(), [fromId, toId](const RouteClosure& closure) {
            return (closure.fromId == fromId && closure.toId == toId) ||
                   (closure.fromId == toId && closure.toId == fromId);
        });
        if (it == closures.end()) {
            closures.push_back({fromId, toId});
        }
    } else {
        closures.erase(
            std::remove_if(closures.begin(), closures.end(), [fromId, toId](const RouteClosure& closure) {
                return (closure.fromId == fromId && closure.toId == toId) ||
                       (closure.fromId == toId && closure.toId == fromId);
            }),
            closures.end());
    }
}
