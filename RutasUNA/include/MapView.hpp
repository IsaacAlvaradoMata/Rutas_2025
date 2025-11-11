#pragma once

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

class MapView : public QWidget {
    Q_OBJECT

public:
    explicit MapView(QWidget* parent = nullptr);

    void setMapPixmap(const QPixmap& pixmap);
    void setMarkers(const std::vector<MapMarker>& markers);
    void setPendingMarker(const std::optional<QPointF>& position);
    void setSelectionEnabled(bool enabled);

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

    QPointF clampToBounds(const QPointF& point) const;
};
