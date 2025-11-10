#pragma once

#include <QFrame>
#include <QString>

class QPushButton;

class SidebarWidget : public QFrame {
    Q_OBJECT

public:
    explicit SidebarWidget(QWidget* parent = nullptr);

signals:
    void menuOptionSelected(const QString& option);

private:
    void setupUi();
    QPushButton* createMenuButton(const QString& text, const QString& objectName);
};
