#include "MapView.hpp"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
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
    QFont font = painter.font();
    font.setPointSizeF(font.pointSizeF() * 0.9);
    painter.setFont(font);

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
