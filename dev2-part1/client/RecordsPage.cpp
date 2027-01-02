#include "client/RecordsPage.h"

#include <QBrush>
#include <QColor>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include <algorithm>

#include "client/Theme.h"
#include "persistence/Records.h"

RecordsPage::RecordsPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(10);

    auto* top = new QHBoxLayout;
    backBtn_ = new QPushButton(QStringLiteral("← 返回主菜单"), this);
    auto* title = new QLabel(QStringLiteral("历史记录"), this);
    title->setObjectName(QStringLiteral("title"));
    refreshBtn_ = new QPushButton(QStringLiteral("刷新"), this);
    top->addWidget(backBtn_);
    top->addSpacing(12);
    top->addWidget(title);
    top->addStretch();
    top->addWidget(refreshBtn_);
    root->addLayout(top);

    summaryLabel_ = new QLabel(QStringLiteral("共 0 条记录 · 胜场 0"), this);
    summaryLabel_->setObjectName(QStringLiteral("muted"));
    root->addWidget(summaryLabel_);

    table_ = new QTableWidget(this);
    table_->setColumnCount(6);
    table_->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("模式"), QStringLiteral("关卡"),
                                       QStringLiteral("结果"), QStringLiteral("步数"), QStringLiteral("用时")});
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setFocusPolicy(Qt::NoFocus);

    QHeaderView* header = table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSectionResizeMode(2, QHeaderView::Stretch);  // 关卡列自适应
    table_->setColumnWidth(0, 170);
    table_->setColumnWidth(1, 130);
    table_->setColumnWidth(3, 70);
    table_->setColumnWidth(4, 70);
    table_->setColumnWidth(5, 110);

    root->addWidget(table_, 1);

    emptyLabel_ = new QLabel(QStringLiteral("还没有历史记录，去闯一关吧！"), this);
    emptyLabel_->setAlignment(Qt::AlignCenter);
    emptyLabel_->setStyleSheet(QStringLiteral("color:#94A3B8;font-size:15px;"));
    root->addWidget(emptyLabel_, 1);
    emptyLabel_->hide();

    connect(backBtn_, &QPushButton::clicked, this, &RecordsPage::backRequested);
    connect(refreshBtn_, &QPushButton::clicked, this, &RecordsPage::refresh);
}

void RecordsPage::refresh() {
    std::vector<persist::GameRecord> records = persist::loadRecords("data/records.csv");
    std::reverse(records.begin(), records.end());  // 最新的在最上面

    int wins = 0;
    for (const persist::GameRecord& r : records) {
        if (r.result == "win") ++wins;
    }
    summaryLabel_->setText(QString("共 %1 条记录 · 胜场 %2").arg(records.size()).arg(wins));

    table_->setRowCount(0);
    if (records.empty()) {
        table_->hide();
        emptyLabel_->show();
        return;
    }
    table_->show();
    emptyLabel_->hide();
    table_->setRowCount(static_cast<int>(records.size()));

    auto makeItem = [](const QString& text, bool center) {
        auto* item = new QTableWidgetItem(text);
        if (center) item->setTextAlignment(Qt::AlignCenter);
        return item;
    };

    for (int i = 0; i < static_cast<int>(records.size()); ++i) {
        const persist::GameRecord& r = records[static_cast<std::size_t>(i)];

        QString modeText;
        if (r.mode == "single") modeText = QStringLiteral("单机闯关");
        else if (r.mode == "battle_host") modeText = QStringLiteral("联机 · 房主");
        else if (r.mode == "battle_guest") modeText = QStringLiteral("联机 · 加入方");
        else modeText = QString::fromStdString(r.mode);

        QString resultText;
        if (r.result == "win") resultText = QStringLiteral("胜");
        else if (r.result == "lose") resultText = QStringLiteral("负");
        else if (r.result == "quit") resultText = QStringLiteral("退出");
        else resultText = QString::fromStdString(r.result);

        QString levelText = QString::fromStdString(r.levelName);
        if (r.autoPath) levelText += QStringLiteral("（自动寻路）");

        table_->setItem(i, 0, makeItem(QString::fromStdString(r.time), true));
        table_->setItem(i, 1, makeItem(modeText, true));
        table_->setItem(i, 2, makeItem(levelText, false));
        QTableWidgetItem* resultItem = makeItem(resultText, true);
        if (r.result == "win") resultItem->setForeground(QBrush(theme::qcolor(theme::kSuccess)));
        else if (r.result == "lose") resultItem->setForeground(QBrush(theme::qcolor(theme::kDanger)));
        table_->setItem(i, 3, resultItem);
        table_->setItem(i, 4, makeItem(QString::number(r.steps), true));
        table_->setItem(i, 5, makeItem(theme::formatMs(r.timeMs), true));
    }
}
