#include "MainWindow.hpp"

#include "SidebarWidget.hpp"

#include <QFile>
#include <QHBoxLayout>
#include <QIODevice>
#include <QLabel>
#include <QMessageBox>
#include <QStatusBar>
#include <QTabBar>
#include <QVBoxLayout>
#include <QStringList>
#include <algorithm>
#include <filesystem>
#include <numeric>

namespace {
constexpr int kSidebarWidth = 260;
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      dataManager(std::filesystem::path("data")) {
    setupUi();
    setupConnections();
    loadStyleSheet();
    loadInitialData();
    applySidebarOptions(0);
}

void MainWindow::setupUi() {
    setWindowTitle(tr("Rutas de Transporte 1.0"));
    showMaximized();

    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    sidebar = new SidebarWidget(central);
    sidebar->setFixedWidth(kSidebarWidth);
    mainLayout->addWidget(sidebar);

    auto* rightContainer = new QWidget(central);
    auto* rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    navigationTabs = new QTabBar(rightContainer);
    navigationTabs->setObjectName("mainTabs");
    navigationTabs->addTab(tr("Red de transporte"));
    navigationTabs->addTab(tr("Gestión de estaciones"));
    navigationTabs->addTab(tr("Cierres de ruta"));
    navigationTabs->addTab(tr("Reportes"));
    rightLayout->addWidget(navigationTabs, 0);

    auto* mapContainer = new QWidget(rightContainer);
    mapContainer->setObjectName("mapContainer");
    auto* mapLayout = new QVBoxLayout(mapContainer);
    mapLayout->setContentsMargins(24, 24, 24, 24);
    mapLayout->setSpacing(16);

    mapTitle = new QLabel(tr("Visualización de rutas"), mapContainer);
    mapTitle->setObjectName("mapTitle");
    mapLayout->addWidget(mapTitle);

    mapView = new MapView(mapContainer);
    mapView->setMinimumSize(860, 560);
    mapView->setMapPixmap(QPixmap(":/images/map.jpeg"));
    mapLayout->addWidget(mapView, 1);

    rightLayout->addWidget(mapContainer, 1);
    mainLayout->addWidget(rightContainer, 1);

    setCentralWidget(central);
    if (statusBar()) {
        statusBar()->showMessage(tr("Listo"));
    }
}

void MainWindow::setupConnections() {
    connect(sidebar, &SidebarWidget::menuOptionSelected, this, &MainWindow::handleSidebarAction);
    connect(navigationTabs, &QTabBar::currentChanged, this, &MainWindow::applySidebarOptions);
    connect(mapView, &MapView::positionSelected, this, &MainWindow::handleMapPosition);
}

void MainWindow::loadStyleSheet() {
    QFile file(":/rutas.qss");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStyleSheet(QString::fromUtf8(file.readAll()));
    }
}

void MainWindow::loadInitialData() {
    stations = dataManager.loadStations();
    for (const auto& station : stations) {
        stationTree.insert(station);
    }
    refreshStationsUI();

    routeSegments = dataManager.loadRoutes();
    refreshRoutesUI();
}

void MainWindow::refreshStationsUI() {
    std::vector<MapMarker> markers;
    markers.reserve(stations.size());
    for (const auto& station : stations) {
        if (station.hasPosition()) {
            MapMarker marker;
            marker.id = station.id;
            marker.name = QString::fromStdString(station.name);
            marker.position = QPointF(station.posX, station.posY);
            markers.push_back(marker);
        }
    }
    mapView->setMarkers(markers);
    sidebar->updateStationOptions(stationOptions());
}

void MainWindow::refreshRoutesUI() {
    std::vector<MapEdge> edges;
    edges.reserve(routeSegments.size());
    for (const auto& segment : routeSegments) {
        const Station* from = findStationById(segment.fromId);
        const Station* to = findStationById(segment.toId);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        edges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), segment.weight});
    }
    mapView->setEdges(edges);
}

QList<QPair<int, QString>> MainWindow::stationOptions() const {
    QList<QPair<int, QString>> options;
    for (const auto& station : stations) {
        options.append({station.id, QString::fromStdString(station.name)});
    }
    return options;
}

const Station* MainWindow::findStationById(int id) const {
    auto it = std::find_if(stations.begin(), stations.end(), [id](const Station& station) { return station.id == id; });
    return it != stations.end() ? &(*it) : nullptr;
}

void MainWindow::handleSidebarAction(const QString& option) {
    if (option == "menuSelectPosition") {
        startPositionSelection();
    } else if (option == "menuAddRoute") {
        addRoute();
    } else if (option == "menuAddStation") {
        addStation();
    } else if (option == "menuDeleteStation") {
        deleteStation();
    } else if (option == "menuFindStation") {
        searchStation();
    } else if (option == "menuInOrder") {
        showTraversalResult(tr("Recorrido InOrden"), stationTree.traverseInOrder());
    } else if (option == "menuPreOrder") {
        showTraversalResult(tr("Recorrido PreOrden"), stationTree.traversePreOrder());
    } else if (option == "menuPostOrder") {
        showTraversalResult(tr("Recorrido PostOrden"), stationTree.traversePostOrder());
    } else if (option == "menuBfs") {
        auto origin = sidebar->selectedOriginStation();
        if (!origin.has_value()) {
            showWarning(tr("Selecciona la estación inicial para el recorrido BFS."));
            return;
        }
        std::vector<MapEdge> highlightEdges;
        auto order = bfsOrder(origin.value(), highlightEdges);
        showGraphTraversal(tr("Recorrido BFS"), order, highlightEdges);
        sidebar->resetRouteSelection();
    } else if (option == "menuDfs") {
        auto origin = sidebar->selectedOriginStation();
        if (!origin.has_value()) {
            showWarning(tr("Selecciona la estación inicial para el recorrido DFS."));
            return;
        }
        std::vector<MapEdge> highlightEdges;
        auto order = dfsOrder(origin.value(), highlightEdges);
        showGraphTraversal(tr("Recorrido DFS"), order, highlightEdges);
        sidebar->resetRouteSelection();
    } else if (option == "menuDijkstra") {
        auto origin = sidebar->selectedOriginStation();
        auto destination = sidebar->selectedDestinationStation();
        if (!origin.has_value() || !destination.has_value()) {
            showWarning(tr("Selecciona estación de origen y destino para Dijkstra."));
            return;
        }
        if (origin.value() == destination.value()) {
            showWarning(tr("El origen y el destino deben ser distintos."));
            return;
        }
        std::vector<MapEdge> highlightPath;
        auto order = dijkstraOrder(origin.value(), destination.value(), highlightPath);
        if (order.empty()) {
            showWarning(tr("No se encontró ruta entre las estaciones seleccionadas."));
            return;
        }
        mapView->setHighlightEdges(highlightPath);

        QStringList lines;
        lines << tr("Ruta más corta (Dijkstra)");
        for (int id : order) {
            const Station* station = findStationById(id);
            if (station) {
                lines << tr("ID %1 - %2").arg(station->id).arg(QString::fromStdString(station->name));
            } else {
                lines << tr("ID %1").arg(id);
            }
        }
        QMessageBox box(QMessageBox::Information, tr("Ruta más corta (Dijkstra)"), lines.join('\n'), QMessageBox::Ok, this);
        box.setModal(true);
        box.adjustSize();
        QRect geom = geometry();
        QPoint pos(geom.center().x() - box.width() / 2, geom.bottom() - box.height() - 80);
        box.move(pos);
        box.exec();
        mapView->setHighlightEdges({});
        std::vector<std::string> names;
        for (int id : order) {
            const Station* station = findStationById(id);
            names.push_back(station ? station->name : std::to_string(id));
        }
        dataManager.appendGraphAlgorithmReport("Dijkstra", names);
        sidebar->resetRouteSelection();
    } else if (option == "menuFloyd") {
        auto origin = sidebar->selectedOriginStation();
        auto destination = sidebar->selectedDestinationStation();
        if (!origin.has_value() || !destination.has_value()) {
            showWarning(tr("Selecciona estación de origen y destino para Floyd."));
            return;
        }
        if (origin.value() == destination.value()) {
            showWarning(tr("El origen y el destino deben ser distintos."));
            return;
        }
        std::vector<MapEdge> highlightPath;
        auto order = floydWarshallOrder(origin.value(), destination.value(), highlightPath);
        if (order.empty()) {
            showWarning(tr("No se encontró ruta entre las estaciones seleccionadas."));
            return;
        }
        mapView->setHighlightEdges(highlightPath);

        QStringList lines;
        lines << tr("Ruta más corta (Floyd)");
        for (int id : order) {
            const Station* station = findStationById(id);
            lines << (station ? tr("ID %1 - %2").arg(station->id).arg(QString::fromStdString(station->name))
                              : tr("ID %1").arg(id));
        }
        QMessageBox box(QMessageBox::Information, tr("Ruta más corta (Floyd)"), lines.join('\n'), QMessageBox::Ok, this);
        box.setModal(true);
        box.adjustSize();
        QRect geom = geometry();
        QPoint pos(geom.center().x() - box.width() / 2, geom.bottom() - box.height() - 80);
        box.move(pos);
        box.exec();
        mapView->setHighlightEdges({});
        std::vector<std::string> names;
        for (int id : order) {
            const Station* station = findStationById(id);
            names.push_back(station ? station->name : std::to_string(id));
        }
        dataManager.appendGraphAlgorithmReport("Floyd-Warshall", names);
        sidebar->resetRouteSelection();
    } else if (option == "menuPrim") {
    } else if (option == tr("Red mínima (Prim)")) {
        auto origin = sidebar->selectedOriginStation();
        if (!origin.has_value()) {
            showWarning(tr("Selecciona la estación inicial para Prim."));
            return;
        }
        std::vector<MapEdge> mstEdges;
        auto order = primOrder(origin.value(), mstEdges);
        if (order.empty()) {
            showWarning(tr("No fue posible generar el árbol de expansión mínima."));
            return;
        }
        mapView->setHighlightEdges(mstEdges);

        QStringList lines;
        lines << tr("Red mínima (Prim)");
        for (int id : order) {
            const Station* station = findStationById(id);
            lines << (station ? tr("ID %1 - %2").arg(station->id).arg(QString::fromStdString(station->name))
                              : tr("ID %1").arg(id));
        }

        QMessageBox box(QMessageBox::Information, tr("Red mínima (Prim)"), lines.join('\n'), QMessageBox::Ok, this);
        box.setModal(true);
        box.adjustSize();
        QRect geom = geometry();
        QPoint pos(geom.center().x() - box.width() / 2, geom.bottom() - box.height() - 80);
        box.move(pos);
        box.exec();

        mapView->setHighlightEdges({});
        std::vector<std::string> names;
        for (int id : order) {
            const Station* station = findStationById(id);
            names.push_back(station ? station->name : std::to_string(id));
        }
        dataManager.appendGraphAlgorithmReport("Prim", names);
        sidebar->resetRouteSelection();
    } else if (option == "menuKruskal") {
        std::vector<std::string> logEntries;
        std::vector<MapEdge> highlightEdges;
        auto mstSegments = kruskalMST(logEntries, highlightEdges);
        if (mstSegments.empty()) {
            showWarning(tr("No fue posible generar el árbol de expansión mínima con Kruskal."));
            return;
        }
        mapView->setHighlightEdges(highlightEdges);

        QStringList lines;
        lines << tr("Red mínima (Kruskal)");
        for (const auto& entry : logEntries) {
            lines << QString::fromStdString(entry);
        }

        QMessageBox box(QMessageBox::Information, tr("Red mínima (Kruskal)"), lines.join('\n'), QMessageBox::Ok, this);
        box.setModal(true);
        box.adjustSize();
        QRect geom = geometry();
        QPoint pos(geom.center().x() - box.width() / 2, geom.bottom() - box.height() - 80);
        box.move(pos);
        box.exec();

        mapView->setHighlightEdges({});
        dataManager.appendGraphAlgorithmReport("Kruskal", logEntries);
        sidebar->resetRouteSelection();
    } else {
        showInfo(tr("Funcionalidad pendiente: %1").arg(option));
    }
}

void MainWindow::startPositionSelection() {
    awaitingPositionSelection = true;
    mapView->setSelectionEnabled(true);
    showInfo(tr("Haz clic en el mapa para seleccionar la posición de la estación."));
}

void MainWindow::handleMapPosition(double normalizedX, double normalizedY) {
    if (!awaitingPositionSelection) {
        return;
    }
    awaitingPositionSelection = false;
    pendingStationPosition = QPointF(normalizedX, normalizedY);
    mapView->setSelectionEnabled(false);
    mapView->setPendingMarker(pendingStationPosition);
    showInfo(tr("Posición seleccionada: (%1, %2)").arg(normalizedX, 0, 'f', 3).arg(normalizedY, 0, 'f', 3));
}

void MainWindow::addStation() {
    const QString idText = sidebar->stationIdText();
    const QString nameText = sidebar->stationNameText();

    if (idText.isEmpty() || nameText.isEmpty()) {
        showWarning(tr("Debes indicar un ID y un nombre para la estación."));
        return;
    }
    if (!pendingStationPosition.has_value()) {
        showWarning(tr("Selecciona una posición en el mapa antes de agregar la estación."));
        return;
    }
    bool ok = false;
    const int stationId = idText.toInt(&ok);
    if (!ok) {
        showWarning(tr("El ID de la estación debe ser un número entero."));
        return;
    }
    if (stationTree.find(stationId)) {
        showWarning(tr("Ya existe una estación con el ID %1.").arg(stationId));
        return;
    }

    Station station;
    station.id = stationId;
    station.name = nameText.toStdString();
    station.route = "";
    station.posX = pendingStationPosition->x();
    station.posY = pendingStationPosition->y();

    stationTree.insert(station);
    stations.push_back(station);
    dataManager.saveStations(stations);

    pendingStationPosition.reset();
    mapView->setPendingMarker(std::nullopt);
    sidebar->clearStationInputs();
    refreshStationsUI();
    showInfo(tr("Estación agregada correctamente."));
}

void MainWindow::addRoute() {
    auto origin = sidebar->selectedOriginStation();
    auto destination = sidebar->selectedDestinationStation();
    QString timeText = sidebar->routeTimeText();

    if (!origin.has_value() || !destination.has_value()) {
        showWarning(tr("Selecciona las estaciones de origen y destino."));
        return;
    }
    if (origin.value() == destination.value()) {
        showWarning(tr("El origen y el destino deben ser distintos."));
        return;
    }
    if (timeText.isEmpty()) {
        showWarning(tr("Indica el tiempo estimado del tramo."));
        return;
    }
    bool ok = false;
    double weight = timeText.toDouble(&ok);
    if (!ok || weight <= 0.0) {
        showWarning(tr("El tiempo debe ser un número positivo."));
        return;
    }

    RouteSegment segment;
    segment.fromId = origin.value();
    segment.toId = destination.value();
    segment.weight = weight;
    segment.closed = false;

    routeSegments.push_back(segment);
    dataManager.saveRoutes(routeSegments);
    refreshRoutesUI();
    sidebar->clearRouteInputs();
    showInfo(tr("Ruta agregada correctamente."));
}

void MainWindow::deleteStation() {
    auto selected = sidebar->selectedStationForDeletion();
    if (!selected.has_value()) {
        showWarning(tr("Selecciona la estación que deseas eliminar."));
        return;
    }
    int stationId = selected.value();
    if (!stationTree.find(stationId)) {
        showWarning(tr("No se encontró la estación seleccionada."));
        return;
    }

    stationTree.remove(stationId);
    stations.erase(std::remove_if(stations.begin(), stations.end(),
                                  [stationId](const Station& station) { return station.id == stationId; }),
                   stations.end());
    routeSegments.erase(std::remove_if(routeSegments.begin(), routeSegments.end(),
                                       [stationId](const RouteSegment& segment) {
                                           return segment.fromId == stationId || segment.toId == stationId;
                                       }),
                        routeSegments.end());
    dataManager.saveStations(stations);
    dataManager.saveRoutes(routeSegments);
    refreshStationsUI();
    refreshRoutesUI();
    showInfo(tr("Estación eliminada correctamente."));
}

void MainWindow::searchStation() {
    auto selected = sidebar->selectedStationForSearch();
    if (!selected.has_value()) {
        showWarning(tr("Selecciona la estación que deseas buscar."));
        return;
    }
    int stationId = selected.value();
    Station* station = stationTree.find(stationId);
    if (!station) {
        showWarning(tr("Estación no encontrada."));
        return;
    }

    if (station->hasPosition()) {
        mapView->setPendingMarker(QPointF(station->posX, station->posY));
    }

    QMessageBox::information(this, tr("Estación encontrada"),
                             tr("ID: %1\nNombre: %2\nCoordenadas: (%3, %4)")
                                 .arg(station->id)
                                 .arg(QString::fromStdString(station->name))
                                 .arg(station->posX, 0, 'f', 3)
                                 .arg(station->posY, 0, 'f', 3));
    mapView->setPendingMarker(std::nullopt);
}

void MainWindow::applySidebarOptions(int tabIndex) {
    if (!sidebar) {
        return;
    }
    if (tabIndex == 0) {
        if (mapTitle) {
            mapTitle->setText(tr("Visualización de rutas"));
        }
        sidebar->showTransportControls();
    } else if (tabIndex == 1) {
        if (mapTitle) {
            mapTitle->setText(tr("Gestión de estaciones"));
        }
        sidebar->showStationControls();
    } else if (tabIndex == 2) {
        if (mapTitle) {
            mapTitle->setText(tr("Cierres de ruta"));
        }
        sidebar->showClosureControls();
    } else if (tabIndex == 3) {
        if (mapTitle) {
            mapTitle->setText(tr("Reportes y consultas"));
        }
        sidebar->showReportControls();
    }

    sidebar->updateStationOptions(stationOptions());
}

void MainWindow::showWarning(const QString& message) {
    QMessageBox::warning(this, tr("Aviso"), message);
}

void MainWindow::showInfo(const QString& message) {
    if (statusBar()) {
        statusBar()->showMessage(message, 4000);
    }
}

void MainWindow::showTraversalResult(const QString& title, const std::vector<Station>& traversal) {
    if (traversal.empty()) {
        showWarning(tr("No hay estaciones registradas para mostrar el %1.").arg(title));
        return;
    }
    QStringList lines;
    lines << title;
    for (const auto& station : traversal) {
        lines << tr("ID %1 - %2").arg(station.id).arg(QString::fromStdString(station.name));
    }
    QMessageBox::information(this, title, lines.join('\n'));
    dataManager.appendTraversalReport(title.toStdString(), traversal);
}

void MainWindow::showGraphTraversal(const QString& title, const std::vector<int>& order, const std::vector<MapEdge>& highlightEdges) {
    if (order.empty()) {
        showWarning(tr("No se pudo completar el %1. Verifica las rutas registradas.").arg(title));
        return;
    }

    QStringList lines;
    lines << title;
    for (int id : order) {
        const Station* station = findStationById(id);
        if (station) {
            lines << tr("ID %1 - %2").arg(station->id).arg(QString::fromStdString(station->name));
        } else {
            lines << tr("ID %1").arg(id);
        }
    }

    mapView->setHighlightEdges(highlightEdges);

    QMessageBox box(QMessageBox::Information, title, lines.join('\n'), QMessageBox::Ok, this);
    box.setModal(true);
    box.adjustSize();
    QRect geom = geometry();
    QPoint pos(geom.center().x() - box.width() / 2, geom.bottom() - box.height() - 80);
    box.move(pos);
    box.exec();

    mapView->setHighlightEdges({});
    std::vector<std::string> names;
    for (int id : order) {
        const Station* station = findStationById(id);
        names.push_back(station ? station->name : std::to_string(id));
    }
    dataManager.appendGraphAlgorithmReport(title.toStdString(), names);
}

std::unordered_map<int, std::vector<int>> MainWindow::buildAdjacency() const {
    std::unordered_map<int, std::vector<int>> adjacency;
    for (const auto& station : stations) {
        adjacency.try_emplace(station.id);
    }
    for (const auto& segment : routeSegments) {
        adjacency[segment.fromId].push_back(segment.toId);
        adjacency[segment.toId].push_back(segment.fromId);
    }
    return adjacency;
}

std::vector<int> MainWindow::bfsOrder(int startId, std::vector<MapEdge>& highlightEdges) const {
    std::vector<int> order;
    highlightEdges.clear();
    auto adjacency = buildAdjacency();
    if (!adjacency.count(startId)) {
        return order;
    }
    std::queue<int> pending;
    std::unordered_set<int> visited;
    std::vector<std::pair<int, int>> discoveryEdges;
    pending.push(startId);
    visited.insert(startId);

    while (!pending.empty()) {
        int current = pending.front();
        pending.pop();
        order.push_back(current);
        for (int neighbor : adjacency[current]) {
            if (visited.insert(neighbor).second) {
                discoveryEdges.emplace_back(current, neighbor);
                pending.push(neighbor);
            }
        }
    }

    for (const auto& [parent, child] : discoveryEdges) {
        const Station* from = findStationById(parent);
        const Station* to = findStationById(child);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        double weight = findRouteWeight(from->id, to->id).value_or(0.0);
        highlightEdges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), weight});
    }
    return order;
}

std::vector<int> MainWindow::dfsOrder(int startId, std::vector<MapEdge>& highlightEdges) const {
    std::vector<int> order;
    highlightEdges.clear();
    auto adjacency = buildAdjacency();
    if (!adjacency.count(startId)) {
        return order;
    }
    std::stack<int> pending;
    std::unordered_set<int> visited;
    std::vector<std::pair<int, int>> discoveryEdges;
    pending.push(startId);

    while (!pending.empty()) {
        int current = pending.top();
        pending.pop();
        if (!visited.insert(current).second) {
            continue;
        }
        order.push_back(current);

        auto& neighbors = adjacency[current];
        for (auto it = neighbors.rbegin(); it != neighbors.rend(); ++it) {
            if (!visited.count(*it)) {
                discoveryEdges.emplace_back(current, *it);
                pending.push(*it);
            }
        }
    }

    for (const auto& [parent, child] : discoveryEdges) {
        const Station* from = findStationById(parent);
        const Station* to = findStationById(child);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        double weight = findRouteWeight(from->id, to->id).value_or(0.0);
        highlightEdges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), weight});
    }
    return order;
}

std::optional<double> MainWindow::findRouteWeight(int fromId, int toId) const {
    for (const auto& segment : routeSegments) {
        if ((segment.fromId == fromId && segment.toId == toId) ||
            (segment.fromId == toId && segment.toId == fromId)) {
            return segment.weight;
        }
    }
    return std::nullopt;
}

std::vector<int> MainWindow::dijkstraOrder(int startId, int targetId, std::vector<MapEdge>& highlightPath) const {
    struct Node {
        double distance;
        int stationId;
        bool operator<(const Node& other) const {
            return distance > other.distance; // min-heap
        }
    };
    std::unordered_map<int, std::vector<std::pair<int, double>>> adjacency;
    for (const auto& station : stations) {
        adjacency.try_emplace(station.id);
    }
    for (const auto& segment : routeSegments) {
        adjacency[segment.fromId].push_back({segment.toId, segment.weight});
        adjacency[segment.toId].push_back({segment.fromId, segment.weight});
    }
    if (!adjacency.count(startId) || !adjacency.count(targetId)) {
        return {};
    }
    std::unordered_map<int, double> distances;
    std::unordered_map<int, int> previous;
    constexpr double kInf = std::numeric_limits<double>::infinity();
    for (const auto& entry : adjacency) {
        distances[entry.first] = kInf;
    }
    distances[startId] = 0.0;

    std::priority_queue<Node> queue;
    queue.push({0.0, startId});

    while (!queue.empty()) {
        Node node = queue.top();
        queue.pop();

        if (node.distance > distances[node.stationId]) {
            continue;
        }
        if (node.stationId == targetId) {
            break;
        }

        for (const auto& [neighbor, weight] : adjacency[node.stationId]) {
            double candidate = node.distance + weight;
            if (candidate < distances[neighbor]) {
                distances[neighbor] = candidate;
                previous[neighbor] = node.stationId;
                queue.push({candidate, neighbor});
            }
        }
    }

    if (!previous.count(targetId) && startId != targetId) {
        return {};
    }

    std::vector<int> path;
    int current = targetId;
    path.push_back(current);
    while (current != startId) {
        auto it = previous.find(current);
        if (it == previous.end()) {
            return {};
        }
        current = it->second;
        path.push_back(current);
    }
    std::reverse(path.begin(), path.end());

    highlightPath.clear();
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        const Station* from = findStationById(path[i]);
        const Station* to = findStationById(path[i + 1]);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        double weight = findRouteWeight(from->id, to->id).value_or(0.0);
        highlightPath.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), weight});
    }

    return path;
}

std::vector<int> MainWindow::floydWarshallOrder(int startId, int targetId, std::vector<MapEdge>& highlightPath) const {
    if (startId == targetId || stations.empty()) {
        return {};
    }
    std::vector<int> ids;
    ids.reserve(stations.size());
    for (const auto& station : stations) {
        ids.push_back(station.id);
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

    std::unordered_map<int, int> index;
    for (size_t i = 0; i < ids.size(); ++i) {
        index[ids[i]] = static_cast<int>(i);
    }
    if (!index.count(startId) || !index.count(targetId)) {
        return {};
    }

    const size_t n = ids.size();
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<std::vector<double>> dist(n, std::vector<double>(n, inf));
    std::vector<std::vector<int>> next(n, std::vector<int>(n, -1));

    for (size_t i = 0; i < n; ++i) {
        dist[i][i] = 0.0;
        next[i][i] = static_cast<int>(i);
    }
    for (const auto& segment : routeSegments) {
        auto itFrom = index.find(segment.fromId);
        auto itTo = index.find(segment.toId);
        if (itFrom == index.end() || itTo == index.end()) {
            continue;
        }
        dist[itFrom->second][itTo->second] = segment.weight;
        dist[itTo->second][itFrom->second] = segment.weight;
        next[itFrom->second][itTo->second] = itTo->second;
        next[itTo->second][itFrom->second] = itFrom->second;
    }

    for (size_t k = 0; k < n; ++k) {
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j) {
                if (dist[i][k] == inf || dist[k][j] == inf) {
                    continue;
                }
                double candidate = dist[i][k] + dist[k][j];
                if (candidate < dist[i][j]) {
                    dist[i][j] = candidate;
                    next[i][j] = next[i][k];
                }
            }
        }
    }

    const int startIdx = index[startId];
    const int targetIdx = index[targetId];
    if (next[startIdx][targetIdx] == -1) {
        return {};
    }

    std::vector<int> path;
    int current = startIdx;
    path.push_back(ids[current]);
    while (current != targetIdx) {
        current = next[current][targetIdx];
        if (current == -1) {
            return {};
        }
        path.push_back(ids[current]);
    }

    highlightPath.clear();
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        const Station* from = findStationById(path[i]);
        const Station* to = findStationById(path[i + 1]);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        double weight = findRouteWeight(from->id, to->id).value_or(0.0);
        highlightPath.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), weight});
    }

    return path;
}

std::vector<int> MainWindow::primOrder(int startId, std::vector<MapEdge>& mstEdges) const {
    std::unordered_map<int, std::vector<std::pair<int, double>>> adjacency;
    for (const auto& station : stations) {
        adjacency.try_emplace(station.id);
    }
    for (const auto& segment : routeSegments) {
        adjacency[segment.fromId].push_back({segment.toId, segment.weight});
        adjacency[segment.toId].push_back({segment.fromId, segment.weight});
    }
    if (!adjacency.count(startId)) {
        return {};
    }

    struct EdgeCandidate {
        double weight;
        int from;
        int to;
        bool operator<(const EdgeCandidate& other) const { return weight > other.weight; }
    };

    std::priority_queue<EdgeCandidate> pq;
    std::unordered_set<int> visited;
    visited.insert(startId);
    for (const auto& edge : adjacency[startId]) {
        pq.push({edge.second, startId, edge.first});
    }

    std::vector<int> order;
    order.push_back(startId);
    mstEdges.clear();

    while (!pq.empty()) {
        auto current = pq.top();
        pq.pop();
        if (visited.count(current.to)) {
            continue;
        }
        visited.insert(current.to);
        order.push_back(current.to);

        const Station* from = findStationById(current.from);
        const Station* to = findStationById(current.to);
        if (from && to && from->hasPosition() && to->hasPosition()) {
            mstEdges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), current.weight});
        }

        for (const auto& edge : adjacency[current.to]) {
            if (!visited.count(edge.first)) {
                pq.push({edge.second, current.to, edge.first});
            }
        }
    }

    if (order.size() <= 1) {
        return {};
    }
    return order;
}

std::vector<RouteSegment> MainWindow::kruskalMST(std::vector<std::string>& logEntries, std::vector<MapEdge>& highlightEdges) const {
    logEntries.clear();
    highlightEdges.clear();
    std::vector<RouteSegment> result;
    if (stations.empty()) {
        return result;
    }

    std::vector<int> ids;
    ids.reserve(stations.size());
    for (const auto& station : stations) {
        ids.push_back(station.id);
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

    std::unordered_map<int, int> index;
    for (size_t i = 0; i < ids.size(); ++i) {
        index[ids[i]] = static_cast<int>(i);
    }

    struct DSU {
        std::vector<int> parent;
        std::vector<int> rank;
        explicit DSU(size_t n) : parent(n), rank(n, 0) {
            std::iota(parent.begin(), parent.end(), 0);
        }
        int find(int x) {
            if (parent[x] != x) {
                parent[x] = find(parent[x]);
            }
            return parent[x];
        }
        bool unite(int a, int b) {
            a = find(a);
            b = find(b);
            if (a == b) {
                return false;
            }
            if (rank[a] < rank[b]) {
                parent[a] = b;
            } else if (rank[a] > rank[b]) {
                parent[b] = a;
            } else {
                parent[b] = a;
                ++rank[a];
            }
            return true;
        }
    } dsu(ids.size());

    std::vector<RouteSegment> edges = routeSegments;
    std::sort(edges.begin(), edges.end(), [](const RouteSegment& a, const RouteSegment& b) {
        return a.weight < b.weight;
    });

    for (const auto& edge : edges) {
        auto itFrom = index.find(edge.fromId);
        auto itTo = index.find(edge.toId);
        if (itFrom == index.end() || itTo == index.end()) {
            continue;
        }
        if (dsu.unite(itFrom->second, itTo->second)) {
            result.push_back(edge);
            const Station* from = findStationById(edge.fromId);
            const Station* to = findStationById(edge.toId);
            if (from && to && from->hasPosition() && to->hasPosition()) {
                highlightEdges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), edge.weight});
                QString entry = QString("%1 - %2 (%3)")
                                    .arg(QString::fromStdString(from->name))
                                    .arg(QString::fromStdString(to->name))
                                    .arg(edge.weight, 0, 'f', 1);
                logEntries.push_back(entry.toStdString());
            }
        }
    }

    return result;
}
