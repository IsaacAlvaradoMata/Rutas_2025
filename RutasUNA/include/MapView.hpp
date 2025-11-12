#pragma once

#include <QColor>
#include <QPointF>
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

struct MapMarker {
    int id{};
    QString name;
    QPointF position; // normalized 0..1
};

struct MapEdge {
    QPointF from;
    QPointF to;
    double weight{};
    bool closed{false};
};

class MapView : public QWidget {
    Q_OBJECT

public:
    explicit MapView(QWidget* parent = nullptr);

    void setMapPixmap(const QPixmap& pixmap);
    void setMarkers(const std::vector<MapMarker>& markers);
    void setPendingMarker(const std::optional<QPointF>& position);
    void setSelectionEnabled(bool enabled);
    void setEdges(const std::vector<MapEdge>& edges);
    void setHighlightEdges(const std::vector<MapEdge>& edges, const QColor& color = QColor("#00ff7f"));

signals:
    void positionSelected(double normalizedX, double normalizedY);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QPixmap basePixmap;
    std::vector<MapMarker> currentMarkers;
    std::optional<QPointF> pendingMarker;
    bool selectionEnabled{false};
    std::vector<MapEdge> edges;
    std::vector<MapEdge> highlightEdges;
    QColor highlightColor{QColor("#00ff7f")};

    QPointF clampToBounds(const QPointF& point) const;
    bool matchesEdge(const MapEdge& a, const MapEdge& b) const;
};
