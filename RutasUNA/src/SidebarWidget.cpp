#include "SidebarWidget.hpp"

#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace {
constexpr int kMenuSpacing = 12;
constexpr int kMenuPadding = 16;
}

SidebarWidget::SidebarWidget(QWidget* parent) : QFrame(parent) {
    setupUi();
}

void SidebarWidget::setupUi() {
    setObjectName("sidebar");
    setFrameShape(QFrame::NoFrame);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(kMenuPadding, kMenuPadding, kMenuPadding, kMenuPadding);
    layout->setSpacing(kMenuSpacing);

    auto* title = new QLabel(tr("Panel de control"), this);
    title->setObjectName("sidebarTitle");
    layout->addWidget(title);

    layout->addWidget(createMenuButton(tr("Estaciones"), "menuStations"));
    layout->addWidget(createMenuButton(tr("Rutas"), "menuRoutes"));
    layout->addWidget(createMenuButton(tr("Cierres"), "menuClosures"));
    layout->addWidget(createMenuButton(tr("Algoritmos"), "menuAlgorithms"));
    layout->addWidget(createMenuButton(tr("Reportes"), "menuReports"));
    layout->addStretch();
}

QPushButton* SidebarWidget::createMenuButton(const QString& text, const QString& objectName) {
    auto* button = new QPushButton(text, this);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setCheckable(false);
    connect(button, &QPushButton::clicked, this, [this, text]() {
        emit menuOptionSelected(text);
    });
    return button;
}
