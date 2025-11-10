#include "MainWindow.hpp"

#include "SidebarWidget.hpp"

#include <QEvent>
#include <QFile>
#include <QIODevice>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
constexpr int kSidebarWidth = 220;
constexpr int kMapInitialWidth = 860;
constexpr int kMapInitialHeight = 560;
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setupUi();
    setupConnections();
    loadStyleSheet();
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

    auto* mapContainer = new QWidget(central);
    mapContainer->setObjectName("mapContainer");
    auto* mapLayout = new QVBoxLayout(mapContainer);
    mapLayout->setContentsMargins(24, 24, 24, 24);
    mapLayout->setSpacing(16);

    auto* mapTitle = new QLabel(tr("Visualización de rutas"), mapContainer);
    mapTitle->setObjectName("mapTitle");
    mapLayout->addWidget(mapTitle);

    mapLabel = new QLabel(mapContainer);
    mapLabel->setObjectName("mapLabel");
    mapLabel->setAlignment(Qt::AlignCenter);
    mapLabel->setMinimumSize(kMapInitialWidth, kMapInitialHeight);
    mapLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mapLabel->setScaledContents(false);
    mapLabel->installEventFilter(this);

    mapPixmap = QPixmap(":/images/map.jpeg");
    if (mapPixmap.isNull()) {
        mapLabel->setText(tr("Agrega un mapa en images/map.jpeg"));
    } else {
        updateMapPixmap();
    }

    mapLayout->addWidget(mapLabel, 1);
    mainLayout->addWidget(mapContainer, 1);

    setCentralWidget(central);
    if (statusBar()) {
        statusBar()->showMessage(tr("Listo"));
    }
}

void MainWindow::setupConnections() {
    connect(sidebar, &SidebarWidget::menuOptionSelected, this, &MainWindow::displayNotification);
}

void MainWindow::loadStyleSheet() {
    QFile file(":/rutas.qss");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStyleSheet(QString::fromUtf8(file.readAll()));
    }
}

void MainWindow::displayNotification(const QString& option) {
    if (statusBar()) {
        statusBar()->showMessage(tr("Seleccionaste %1").arg(option), 3000);
    }
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == mapLabel && event->type() == QEvent::Resize) {
        updateMapPixmap();
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateMapPixmap();
}

void MainWindow::updateMapPixmap() {
    if (mapPixmap.isNull() || !mapLabel) {
        return;
    }

    const QSize targetSize = mapLabel->size();
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        return;
    }

    QPixmap scaled = mapPixmap.scaled(targetSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    mapLabel->setPixmap(scaled);
}
