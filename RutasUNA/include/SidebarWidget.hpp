#pragma once

#include <QFrame>
#include <QList>
#include <QPair>
#include <QString>
#include <optional>

class QPushButton;
class QComboBox;
class QVBoxLayout;
class QLineEdit;
class QCheckBox;

class SidebarWidget : public QFrame {
    Q_OBJECT

public:
    explicit SidebarWidget(QWidget* parent = nullptr);
    void setMenuOptions(const QStringList& options);
    void showClosureControls();
    void showStationControls();
    void showReportControls();
    void showTransportControls();
    void updateStationOptions(const QList<QPair<int, QString>>& options);
    void updateRouteOptions(const QList<QPair<int, QString>>& options);
    QString stationIdText() const;
    QString stationNameText() const;
    QString routeTimeText() const;
    std::optional<int> selectedStationForDeletion() const;
    std::optional<int> selectedStationForSearch() const;
    std::optional<int> selectedOriginStation() const;
    std::optional<int> selectedDestinationStation() const;
    std::optional<QPair<int, int>> selectedRouteForClosure() const;
    void clearStationInputs();
    void clearRouteInputs();
    void resetRouteSelection();

signals:
    void menuOptionSelected(const QString& option);

private:
    QVBoxLayout* contentLayout{};
    QComboBox* originCombo{};
    QComboBox* destinationCombo{};
    QComboBox* deleteCombo{};
    QComboBox* searchCombo{};
    QComboBox* routeCombo{};
    QLineEdit* stationIdInput{};
    QLineEdit* stationNameInput{};
    QLineEdit* routeTimeInput{};
    QCheckBox* loadClosuresCheck{};

    void setupUi();
    QPushButton* createMenuButton(const QString& text, const QString& objectName);
    void clearContent();
    QComboBox* createComboBox(const QString& placeholder);
    QLineEdit* createLineEdit(const QString& placeholder);
    QFrame* createSeparator();
    void resetContentMetrics();
    void populateCombo(QComboBox* combo, const QList<QPair<int, QString>>& options) const;
};
