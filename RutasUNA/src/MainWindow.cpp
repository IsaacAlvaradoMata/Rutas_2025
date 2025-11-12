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
    if (option == tr("Seleccionar posición")) {
        startPositionSelection();
    } else if (option == tr("Agregar ruta")) {
        addRoute();
    } else if (option == tr("Agregar estación")) {
        addStation();
    } else if (option == tr("Eliminar estación")) {
        deleteStation();
    } else if (option == tr("Buscar estación")) {
        searchStation();
    } else if (option == tr("Recorrido InOrden")) {
        showTraversalResult(tr("Recorrido InOrden"), stationTree.traverseInOrder());
    } else if (option == tr("Recorrido PreOrden")) {
        showTraversalResult(tr("Recorrido PreOrden"), stationTree.traversePreOrder());
    } else if (option == tr("Recorrido PostOrden")) {
        showTraversalResult(tr("Recorrido PostOrden"), stationTree.traversePostOrder());
    } else if (option == tr("Recorrido BFS")) {
        auto origin = sidebar->selectedOriginStation();
        if (!origin.has_value()) {
            showWarning(tr("Selecciona la estación inicial para el recorrido BFS."));
            return;
        }
        showGraphTraversal(tr("Recorrido BFS"), bfsOrder(origin.value()));
    } else if (option == tr("Recorrido DFS")) {
        auto origin = sidebar->selectedOriginStation();
        if (!origin.has_value()) {
            showWarning(tr("Selecciona la estación inicial para el recorrido DFS."));
            return;
        }
        showGraphTraversal(tr("Recorrido DFS"), dfsOrder(origin.value()));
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

void MainWindow::showGraphTraversal(const QString& title, const std::vector<int>& order) {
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

    std::vector<MapEdge> highlightEdges;
    for (size_t i = 0; i + 1 < order.size(); ++i) {
        const Station* from = findStationById(order[i]);
        const Station* to = findStationById(order[i + 1]);
        if (!from || !to || !from->hasPosition() || !to->hasPosition()) {
            continue;
        }
        double weight = findRouteWeight(from->id, to->id).value_or(0.0);
        highlightEdges.push_back({QPointF(from->posX, from->posY), QPointF(to->posX, to->posY), weight});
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

std::vector<int> MainWindow::bfsOrder(int startId) const {
    std::vector<int> order;
    auto adjacency = buildAdjacency();
    if (!adjacency.count(startId)) {
        return order;
    }
    std::queue<int> pending;
    std::unordered_set<int> visited;
    pending.push(startId);
    visited.insert(startId);

    while (!pending.empty()) {
        int current = pending.front();
        pending.pop();
        order.push_back(current);
        for (int neighbor : adjacency[current]) {
            if (visited.insert(neighbor).second) {
                pending.push(neighbor);
            }
        }
    }
    return order;
}

std::vector<int> MainWindow::dfsOrder(int startId) const {
    std::vector<int> order;
    auto adjacency = buildAdjacency();
    if (!adjacency.count(startId)) {
        return order;
    }
    std::stack<int> pending;
    std::unordered_set<int> visited;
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
                pending.push(*it);
            }
        }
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
