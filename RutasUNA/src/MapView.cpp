#include "MapView.hpp"

#include <QColor>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QtGlobal>
#include <algorithm>

namespace {
constexpr double kMarkerRadius = 12.0;
constexpr double kPendingRadius = 14.0;
constexpr double kLabelOffset = 18.0;
}

MapView::MapView(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setCursor(Qt::ArrowCursor);
}

void MapView::setMapPixmap(const QPixmap& pixmap) {
    basePixmap = pixmap;
    update();
}

void MapView::setMarkers(const std::vector<MapMarker>& markers) {
    currentMarkers = markers;
    update();
}

void MapView::setPendingMarker(const std::optional<QPointF>& position) {
    pendingMarker = position;
    update();
}

void MapView::setSelectionEnabled(bool enabled) {
    selectionEnabled = enabled;
    setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
}

void MapView::setEdges(const std::vector<MapEdge>& newEdges) {
    edges = newEdges;
    update();
}

void MapView::setHighlightEdges(const std::vector<MapEdge>& newEdges, const QColor& color) {
    highlightEdges = newEdges;
    highlightColor = color;
    update();
}

void MapView::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (!basePixmap.isNull()) {
        painter.drawPixmap(rect(), basePixmap);
    } else {
        painter.fillRect(rect(), QColor("#0d1320"));
    }

    painter.setPen(Qt::NoPen);
    QFont labelFont = painter.font();
    labelFont.setPointSizeF(labelFont.pointSizeF() * 1.1);
    painter.setFont(labelFont);

    for (const auto& edge : edges) {
        bool highlighted = std::any_of(highlightEdges.begin(), highlightEdges.end(),
                                       [this, &edge](const MapEdge& candidate) { return matchesEdge(edge, candidate); });

        QColor baseColor = edge.closed ? QColor("#ff4d4f") : QColor("#ffd60a");
        QPen pen = highlighted ? QPen(highlightColor, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)
                               : QPen(baseColor, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);

        const double x1 = edge.from.x() * width();
        const double y1 = edge.from.y() * height();
        const double x2 = edge.to.x() * width();
        const double y2 = edge.to.y() * height();
        painter.drawLine(QPointF(x1, y1), QPointF(x2, y2));

        QPointF midpoint((x1 + x2) / 2.0, (y1 + y2) / 2.0);
        QColor labelColor = edge.closed ? QColor("#ff4d4f") : QColor("#ff8c00");
        painter.setPen(highlighted ? QPen(highlightColor) : QPen(labelColor));
        painter.drawText(midpoint + QPointF(0, -4), QString::number(edge.weight, 'f', 1));
        painter.setPen(pen);
    }

    painter.setBrush(QColor("#4cc9f0"));
    painter.setPen(Qt::NoPen);
    for (const auto& marker : currentMarkers) {
        const double x = marker.position.x() * width();
        const double y = marker.position.y() * height();
        painter.drawEllipse(QPointF(x, y), kMarkerRadius, kMarkerRadius);
        painter.setPen(QPen(QColor("#39ff14")));
        painter.drawText(QPointF(x - kMarkerRadius, y - kLabelOffset), marker.name);
        painter.setPen(Qt::NoPen);
    }

    if (pendingMarker.has_value()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor("#f4a261"), 2, Qt::DashLine));
        const double x = pendingMarker->x() * width();
        const double y = pendingMarker->y() * height();
        painter.drawEllipse(QPointF(x, y), kPendingRadius, kPendingRadius);
    }

}

bool MapView::matchesEdge(const MapEdge& a, const MapEdge& b) const {
    auto samePoint = [](const QPointF& lhs, const QPointF& rhs) {
        return qFuzzyCompare(lhs.x(), rhs.x()) && qFuzzyCompare(lhs.y(), rhs.y());
    };
    return (samePoint(a.from, b.from) && samePoint(a.to, b.to)) || (samePoint(a.from, b.to) && samePoint(a.to, b.from));
}

void MapView::mousePressEvent(QMouseEvent* event) {
    if (!selectionEnabled || basePixmap.isNull()) {
        QWidget::mousePressEvent(event);
        return;
    }
    QPointF point = clampToBounds(event->pos());
    const double normalizedX = point.x() / width();
    const double normalizedY = point.y() / height();
    emit positionSelected(normalizedX, normalizedY);
    event->accept();
}

QPointF MapView::clampToBounds(const QPointF& point) const {
    double x = std::clamp(point.x(), 0.0, static_cast<double>(width()));
    double y = std::clamp(point.y(), 0.0, static_cast<double>(height()));
    return {x, y};
}
