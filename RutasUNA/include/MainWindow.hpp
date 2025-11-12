#pragma once

#include "DataManager.hpp"
#include "MapView.hpp"
#include "StationBST.hpp"

#include <QMainWindow>
#include <QPointF>
#include <QList>
#include <QPair>
#include <optional>
#include <queue>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class QLabel;
class QTabBar;
class SidebarWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    SidebarWidget* sidebar{};
    QTabBar* navigationTabs{};
    QLabel* mapTitle{};
    MapView* mapView{};

    DataManager dataManager;
    StationBST stationTree;
    std::vector<Station> stations;
    std::vector<RouteSegment> routeSegments;
    std::optional<QPointF> pendingStationPosition;
    bool awaitingPositionSelection{false};

    void setupUi();
    void setupConnections();
    void loadStyleSheet();
    void handleSidebarAction(const QString& option);
    void applySidebarOptions(int tabIndex);
    void startPositionSelection();
    void handleMapPosition(double normalizedX, double normalizedY);
    void addStation();
    void deleteStation();
    void searchStation();
    void loadInitialData();
    void refreshStationsUI();
    void refreshRoutesUI();
    QList<QPair<int, QString>> stationOptions() const;
    const Station* findStationById(int id) const;
    std::unordered_map<int, std::vector<int>> buildAdjacency() const;
    std::vector<int> bfsOrder(int startId) const;
    std::vector<int> dfsOrder(int startId) const;
    std::optional<double> findRouteWeight(int fromId, int toId) const;
    void showWarning(const QString& message);
    void showInfo(const QString& message);
    void showTraversalResult(const QString& title, const std::vector<Station>& traversal);
    void showGraphTraversal(const QString& title, const std::vector<int>& order);
    void addRoute();
};
