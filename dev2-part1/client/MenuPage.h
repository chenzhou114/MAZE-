#pragma once
// B 组 · 主菜单页

#include <QWidget>

class MenuPage : public QWidget {
    Q_OBJECT
public:
    explicit MenuPage(QWidget* parent = nullptr);

signals:
    void singlePlayerRequested();
    void multiplayerRequested();
    void recordsRequested();
    void quitRequested();
};
