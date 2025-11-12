#include "SidebarWidget.hpp"

#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVariant>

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

    auto* contentWidget = new QWidget(this);
    contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(0, kMenuSpacing, 0, kMenuSpacing);
    contentLayout->setSpacing(kMenuSpacing);
    layout->addWidget(contentWidget);

    loadClosuresCheck = new QCheckBox(tr("Cargar cierres de rutas"), contentWidget);
    loadClosuresCheck->setObjectName("loadClosuresCheck");
    loadClosuresCheck->hide();
    connect(loadClosuresCheck, &QCheckBox::toggled, this, [this](bool checked) {
        emit menuOptionSelected(checked ? "checkboxLoadClosuresOn" : "checkboxLoadClosuresOff");
    });

    layout->addStretch();
}

QPushButton* SidebarWidget::createMenuButton(const QString& text, const QString& objectName) {
    auto* button = new QPushButton(text, this);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setCheckable(false);
    const QString payload = objectName.isEmpty() ? text : objectName;
    connect(button, &QPushButton::clicked, this, [this, payload]() {
        emit menuOptionSelected(payload);
    });
    return button;
}

void SidebarWidget::setMenuOptions(const QStringList& options) {
    clearContent();
    resetContentMetrics();
    for (const auto& text : options) {
        contentLayout->addWidget(createMenuButton(text, text));
    }
    originCombo = nullptr;
    destinationCombo = nullptr;
    deleteCombo = nullptr;
    searchCombo = nullptr;
    stationIdInput = nullptr;
    stationNameInput = nullptr;
    routeTimeInput = nullptr;
}

void SidebarWidget::showClosureControls() {
    clearContent();
    resetContentMetrics();
    routeCombo = createComboBox(tr("Seleccione ruta"));
    originCombo = nullptr;
    destinationCombo = nullptr;
    contentLayout->addWidget(routeCombo);

    contentLayout->addWidget(createMenuButton(tr("Cerrar ruta"), "menuCloseRoute"));
    contentLayout->addWidget(createSeparator());
    contentLayout->addWidget(createMenuButton(tr("Guardar rutas"), "menuSaveRoutes"));
    contentLayout->addWidget(createMenuButton(tr("Ver cierres"), "menuViewClosures"));
    contentLayout->addWidget(createMenuButton(tr("Reabrir todas las rutas"), "menuReopenRoutes"));

    deleteCombo = nullptr;
    searchCombo = nullptr;
    stationIdInput = nullptr;
    stationNameInput = nullptr;
    routeTimeInput = nullptr;
}

void SidebarWidget::showStationControls() {
    clearContent();
    resetContentMetrics();

    auto* idLabel = new QLabel(tr("ID de estación"), this);
    contentLayout->addWidget(idLabel);
    stationIdInput = createLineEdit(tr("Ingrese ID"));
    contentLayout->addWidget(stationIdInput);

    auto* nameLabel = new QLabel(tr("Nombre de estación"), this);
    contentLayout->addWidget(nameLabel);
    stationNameInput = createLineEdit(tr("Ingrese nombre"));
    contentLayout->addWidget(stationNameInput);

    contentLayout->addWidget(createMenuButton(tr("Seleccionar posición"), "menuSelectPosition"));
    contentLayout->addWidget(createMenuButton(tr("Agregar estación"), "menuAddStation"));
    contentLayout->addWidget(createSeparator());

    deleteCombo = createComboBox(tr("Seleccione estación a eliminar"));
    contentLayout->addWidget(deleteCombo);
    contentLayout->addWidget(createMenuButton(tr("Eliminar estación"), "menuDeleteStation"));
    contentLayout->addWidget(createSeparator());

    searchCombo = createComboBox(tr("Seleccione estación a buscar"));
    contentLayout->addWidget(searchCombo);
    contentLayout->addWidget(createMenuButton(tr("Buscar estación"), "menuFindStation"));
    contentLayout->addWidget(createSeparator());

    contentLayout->addWidget(createMenuButton(tr("Recorrido InOrden"), "menuInOrder"));
    contentLayout->addWidget(createMenuButton(tr("Recorrido PreOrden"), "menuPreOrder"));
    contentLayout->addWidget(createMenuButton(tr("Recorrido PostOrden"), "menuPostOrder"));

    originCombo = nullptr;
    destinationCombo = nullptr;
    routeCombo = nullptr;
    routeTimeInput = nullptr;

    if (loadClosuresCheck) {
        loadClosuresCheck->setParent(this);
        loadClosuresCheck->hide();
    }
}

void SidebarWidget::showReportControls() {
    clearContent();
    resetContentMetrics();
    contentLayout->addWidget(createMenuButton(tr("Ver rutas y conexiones"), "menuViewRoutes"));
    contentLayout->addWidget(createMenuButton(tr("Estaciones ordenadas"), "menuOrderedStations"));
    contentLayout->addWidget(createMenuButton(tr("Exportar reportes"), "menuExportReports"));

    originCombo = nullptr;
    destinationCombo = nullptr;
    deleteCombo = nullptr;
    searchCombo = nullptr;
    stationIdInput = nullptr;
    stationNameInput = nullptr;
    routeCombo = nullptr;
    routeTimeInput = nullptr;
}

void SidebarWidget::showTransportControls() {
    clearContent();
    resetContentMetrics();
    originCombo = createComboBox(tr("Seleccione estación origen"));
    destinationCombo = createComboBox(tr("Seleccione estación destino"));
    contentLayout->addWidget(originCombo);
    contentLayout->addWidget(destinationCombo);

    contentLayout->addWidget(createSeparator());

    auto* timeLabel = new QLabel(tr("Tiempo estimado (minutos)"), this);
    contentLayout->addWidget(timeLabel);
    routeTimeInput = createLineEdit(tr("Ej. 12"));
    contentLayout->addWidget(routeTimeInput);

    contentLayout->addWidget(createMenuButton(tr("Agregar ruta"), "menuAddRoute"));

    contentLayout->addWidget(createSeparator());

    const QList<QPair<QString, QString>> actions = {
        {tr("Recorrido BFS"), "menuBfs"},
        {tr("Recorrido DFS"), "menuDfs"},
        {tr("Ruta más corta (Dijkstra)"), "menuDijkstra"},
        {tr("Ruta más corta (Floyd)"), "menuFloyd"},
        {tr("Red mínima (Prim)"), "menuPrim"},
        {tr("Red mínima (Kruskal)"), "menuKruskal"},
    };
    for (const auto& action : actions) {
        contentLayout->addWidget(createMenuButton(action.first, action.second));
    }

    if (loadClosuresCheck) {
        loadClosuresCheck->setParent(contentLayout->parentWidget());
        loadClosuresCheck->show();
        contentLayout->addWidget(loadClosuresCheck);
    }

    deleteCombo = nullptr;
    searchCombo = nullptr;
    stationIdInput = nullptr;
    stationNameInput = nullptr;
    routeCombo = nullptr;
}

void SidebarWidget::clearContent() {
    if (!contentLayout) {
        return;
    }
    while (contentLayout->count() > 0) {
        auto* item = contentLayout->takeAt(0);
        if (!item) {
            continue;
        }
        if (auto* widget = item->widget()) {
            if (widget == loadClosuresCheck) {
                loadClosuresCheck->hide();
                loadClosuresCheck->setParent(this);
            } else {
                widget->deleteLater();
            }
        }
        delete item;
    }
    contentLayout->setSpacing(kMenuSpacing);
    contentLayout->setContentsMargins(0, kMenuSpacing, 0, kMenuSpacing);
}

QComboBox* SidebarWidget::createComboBox(const QString& placeholder) {
    auto* combo = new QComboBox(this);
    combo->setObjectName(placeholder);
    combo->addItem(placeholder);
    combo->setEnabled(false);
    combo->setProperty("placeholder", placeholder);
    return combo;
}

QLineEdit* SidebarWidget::createLineEdit(const QString& placeholder) {
    auto* edit = new QLineEdit(this);
    edit->setPlaceholderText(placeholder);
    return edit;
}

QFrame* SidebarWidget::createSeparator() {
    auto* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setContentsMargins(0, kMenuSpacing / 2, 0, kMenuSpacing / 2);
    return line;
}

void SidebarWidget::resetContentMetrics() {
    if (!contentLayout) {
        return;
    }
    contentLayout->setSpacing(kMenuSpacing);
    contentLayout->setContentsMargins(0, kMenuSpacing, 0, kMenuSpacing);
}

void SidebarWidget::populateCombo(QComboBox* combo, const QList<QPair<int, QString>>& options) const {
    if (!combo) {
        return;
    }
    const QString placeholder = combo->property("placeholder").toString();
    combo->blockSignals(true);
    combo->clear();
    combo->addItem(placeholder, QVariant());
    for (const auto& option : options) {
        combo->addItem(option.second, option.first);
    }
    combo->setEnabled(!options.isEmpty());
    combo->setCurrentIndex(0);
    combo->blockSignals(false);
}

void SidebarWidget::updateStationOptions(const QList<QPair<int, QString>>& options) {
    populateCombo(originCombo, options);
    populateCombo(destinationCombo, options);
    populateCombo(deleteCombo, options);
    populateCombo(searchCombo, options);
}

void SidebarWidget::updateRouteOptions(const QList<QPair<int, QString>>& options) {
    populateCombo(routeCombo, options);
}

QString SidebarWidget::stationIdText() const {
    return stationIdInput ? stationIdInput->text().trimmed() : QString();
}

QString SidebarWidget::stationNameText() const {
    return stationNameInput ? stationNameInput->text().trimmed() : QString();
}

QString SidebarWidget::routeTimeText() const {
    return routeTimeInput ? routeTimeInput->text().trimmed() : QString();
}

void SidebarWidget::clearStationInputs() {
    if (stationIdInput) {
        stationIdInput->clear();
    }
    if (stationNameInput) {
        stationNameInput->clear();
    }
}

std::optional<int> SidebarWidget::selectedStationForDeletion() const {
    if (!deleteCombo || deleteCombo->currentIndex() <= 0) {
        return std::nullopt;
    }
    bool ok = false;
    int value = deleteCombo->currentData().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

std::optional<int> SidebarWidget::selectedStationForSearch() const {
    if (!searchCombo || searchCombo->currentIndex() <= 0) {
        return std::nullopt;
    }
    bool ok = false;
    int value = searchCombo->currentData().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

std::optional<int> SidebarWidget::selectedOriginStation() const {
    if (!originCombo || originCombo->currentIndex() <= 0) {
        return std::nullopt;
    }
    bool ok = false;
    int value = originCombo->currentData().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

std::optional<int> SidebarWidget::selectedDestinationStation() const {
    if (!destinationCombo || destinationCombo->currentIndex() <= 0) {
        return std::nullopt;
    }
    bool ok = false;
    int value = destinationCombo->currentData().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

std::optional<QPair<int, int>> SidebarWidget::selectedRouteForClosure() const {
    if (!routeCombo || routeCombo->currentIndex() <= 0) {
        return std::nullopt;
    }
    bool ok = false;
    int encoded = routeCombo->currentData().toInt(&ok);
    if (!ok) {
        return std::nullopt;
    }
    int fromId = encoded / 100000;
    int toId = encoded % 100000;
    return QPair<int, int>(fromId, toId);
}

void SidebarWidget::clearRouteInputs() {
    if (routeTimeInput) {
        routeTimeInput->clear();
    }
    resetRouteSelection();
}

void SidebarWidget::resetRouteSelection() {
    if (originCombo) {
        originCombo->setCurrentIndex(0);
    }
    if (destinationCombo) {
        destinationCombo->setCurrentIndex(0);
    }
    if (routeCombo) {
        routeCombo->setCurrentIndex(0);
    }
}
