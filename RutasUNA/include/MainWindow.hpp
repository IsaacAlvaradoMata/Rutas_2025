#pragma once

#include <QMainWindow>
#include <QPixmap>

class QLabel;
class SidebarWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    SidebarWidget* sidebar{};
    QLabel* mapLabel{};
    QPixmap mapPixmap;

    void setupUi();
    void setupConnections();
    void loadStyleSheet();
    void displayNotification(const QString& option);
    void updateMapPixmap();
};
