#include "client/MenuPage.h"

#include <QFont>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

MenuPage::MenuPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);
    root->addStretch(2);

    auto* title = new QLabel(QStringLiteral("迷宫闯关对战系统"), this);
    title->setObjectName(QStringLiteral("title"));
    title->setAlignment(Qt::AlignCenter);
    QFont titleFont = title->font();
    titleFont.setPixelSize(34);
    title->setFont(titleFont);

    auto* subtitle = new QLabel(QStringLiteral("红石机关 · 一键寻路 · 局域网双人对战"), this);
    subtitle->setObjectName(QStringLiteral("muted"));
    subtitle->setAlignment(Qt::AlignCenter);

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addSpacing(26);

    auto addMenuButton = [this, root](const QString& text, const char* kind) {
        auto* btn = new QPushButton(text, this);
        btn->setProperty("kind", kind);
        btn->setMinimumSize(260, 48);
        btn->setCursor(Qt::PointingHandCursor);
        root->addWidget(btn, 0, Qt::AlignHCenter);
        return btn;
    };

    QPushButton* singleBtn = addMenuButton(QStringLiteral("单人闯关"), "primary");
    QPushButton* multiBtn = addMenuButton(QStringLiteral("联机对战"), "menu");
    QPushButton* recordsBtn = addMenuButton(QStringLiteral("历史记录"), "menu");
    QPushButton* quitBtn = addMenuButton(QStringLiteral("退出游戏"), "menu");

    root->addStretch(3);

    connect(singleBtn, &QPushButton::clicked, this, &MenuPage::singlePlayerRequested);
    connect(multiBtn, &QPushButton::clicked, this, &MenuPage::multiplayerRequested);
    connect(recordsBtn, &QPushButton::clicked, this, &MenuPage::recordsRequested);
    connect(quitBtn, &QPushButton::clicked, this, &MenuPage::quitRequested);
}
