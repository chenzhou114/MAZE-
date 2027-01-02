#pragma once
// B 组 · 历史记录页：读取 data/records.csv，倒序展示

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

class RecordsPage : public QWidget {
    Q_OBJECT
public:
    explicit RecordsPage(QWidget* parent = nullptr);

public slots:
    void refresh();

signals:
    void backRequested();

private:
    QLabel* summaryLabel_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* backBtn_ = nullptr;
    QPushButton* refreshBtn_ = nullptr;
};
