#include "client/SinglePage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "client/Theme.h"
#include "core/PathFinder.h"
#include "persistence/MapIO.h"
#include "persistence/Records.h"

namespace {
constexpr int kTickMs = 30;        // 界面刷新周期
constexpr long long kAutoStepMs = 80;  // 自动寻路每步间隔

// 由相邻两格反推方向（0 上 1 右 2 下 3 左），非相邻返回 -1
int dirBetween(core::Pos from, core::Pos to) {
    const int dr = to.r - from.r;
    const int dc = to.c - from.c;
    if (dr == -1 && dc == 0) return 0;
    if (dr == 0 && dc == 1) return 1;
    if (dr == 1 && dc == 0) return 2;
    if (dr == 0 && dc == -1) return 3;
    return -1;
}
}  // namespace

SinglePage::SinglePage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(10);

    // 顶栏：返回 / 关卡名 / 最佳纪录
    auto* top = new QHBoxLayout;
    backBtn_ = new QPushButton(QStringLiteral("← 返回选关"), this);
    titleLabel_ = new QLabel(QStringLiteral("关卡"), this);
    titleLabel_->setObjectName(QStringLiteral("title"));
    bestLabel_ = new QLabel(QStringLiteral("最佳纪录 —"), this);
    bestLabel_->setObjectName(QStringLiteral("muted"));
    top->addWidget(backBtn_);
    top->addSpacing(12);
    top->addWidget(titleLabel_);
    top->addStretch();
    top->addWidget(bestLabel_);
    root->addLayout(top);

    // HUD：步数 / 用时 / 状态提示
    auto* hud = new QHBoxLayout;
    stepsLabel_ = new QLabel(QStringLiteral("步数 0"), this);
    timeLabel_ = new QLabel(QStringLiteral("用时 00:00.000"), this);
    statusLabel_ = new QLabel(QStringLiteral("按方向键 / WASD 开始移动，或点「一键寻路」"), this);
    statusLabel_->setStyleSheet(QStringLiteral("color:#475569;"));
    hud->addWidget(stepsLabel_);
    hud->addSpacing(18);
    hud->addWidget(timeLabel_);
    hud->addSpacing(18);
    hud->addWidget(statusLabel_, 1);
    root->addLayout(hud);

    view_ = new MazeView(this);
    view_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    root->addWidget(view_, 1);

    // 通关结算条
    resultLabel_ = new QLabel(this);
    resultLabel_->setAlignment(Qt::AlignCenter);
    resultLabel_->setWordWrap(true);
    resultLabel_->hide();
    root->addWidget(resultLabel_);

    // 底部按钮
    auto* bottom = new QHBoxLayout;
    restartBtn_ = new QPushButton(QStringLiteral("重新开始"), this);
    autoBtn_ = new QPushButton(QStringLiteral("一键寻路"), this);
    autoBtn_->setProperty("kind", "primary");
    bottom->addStretch();
    bottom->addWidget(restartBtn_);
    bottom->addWidget(autoBtn_);
    bottom->addStretch();
    root->addLayout(bottom);

    tickTimer_ = new QTimer(this);
    tickTimer_->setInterval(kTickMs);
    connect(tickTimer_, &QTimer::timeout, this, &SinglePage::onTick);
    connect(view_, &MazeView::moveRequested, this, &SinglePage::onMoveRequested);
    connect(backBtn_, &QPushButton::clicked, this, &SinglePage::backRequested);
    connect(restartBtn_, &QPushButton::clicked, this, &SinglePage::onRestartClicked);
    connect(autoBtn_, &QPushButton::clicked, this, &SinglePage::onAutoPathClicked);
}

void SinglePage::startLevel(int levelId, const QString& name, const core::GameLevel& level) {
    level_ = level;
    levelId_ = levelId;
    levelName_ = name;
    if (!name.isEmpty()) level_.maze.setName(name.toStdString());
    level_.circuit.reset();
    session_.reset(level_, 1);

    started_ = false;
    finished_ = false;
    autoPath_ = false;
    autoWalking_ = false;
    autoRoute_.clear();
    autoIndex_ = 0;
    nextAutoStepMs_ = 0;

    // 随机迷宫 levelId = -1，不查最佳纪录
    hasBest_ = false;
    bestMs_ = 0;
    if (levelId_ >= 0) {
        const std::vector<persist::GameRecord> records = persist::loadRecords("data/records.csv");
        const std::optional<persist::GameRecord> best = persist::bestSingle(records, levelId_);
        if (best.has_value()) {
            hasBest_ = true;
            bestMs_ = best->timeMs;
        }
    }

    titleLabel_->setText(name);
    bestLabel_->setText(hasBest_ ? QStringLiteral("最佳纪录 %1").arg(theme::formatMs(bestMs_))
                                 : QStringLiteral("最佳纪录 —"));
    resultLabel_->hide();
    restartBtn_->setEnabled(true);
    autoBtn_->setEnabled(true);
    autoBtn_->setText(QStringLiteral("一键寻路"));
    setStatus(QStringLiteral("按方向键 / WASD 开始移动，或点「一键寻路」"));

    view_->setCompact(false);
    view_->clearMaze();
    view_->setLevel(level_);
    view_->setPath({});
    view_->setVisited({});
    refreshMarks();
    refreshHud();

    tickTimer_->start(kTickMs);
    view_->setFocus();
}

void SinglePage::stop() {
    tickTimer_->stop();
    autoWalking_ = false;
}

void SinglePage::stopAuto() {
    autoWalking_ = false;
    if (!finished_) autoBtn_->setText(QStringLiteral("一键寻路"));
}

void SinglePage::setStatus(const QString& text, bool warn) {
    statusLabel_->setText(text);
    statusLabel_->setStyleSheet(warn ? QStringLiteral("color:#B91C1C;font-weight:600;")
                                     : QStringLiteral("color:#475569;"));
}

void SinglePage::refreshMarks() {
    if (level_.maze.rows() <= 0) return;
    const long long now = theme::nowMs();
    view_->setSignals(session_.circuit().signalValues());
    view_->setConsumedTraps(session_.consumedTraps());

    MazeView::PlayerMark mark;
    mark.pos = session_.playerPos(0);
    mark.color = QColor(theme::kPrimary);
    mark.label = QStringLiteral("1");
    mark.stunned = session_.stunRemainMs(0, now) > 0;
    view_->setPlayers({mark});
}

void SinglePage::refreshHud() {
    if (level_.maze.rows() <= 0) return;
    stepsLabel_->setText(QStringLiteral("步数 %1").arg(session_.stepsOf(0)));
    long long ms = 0;
    if (started_ || finished_) ms = session_.elapsedMs(theme::nowMs());
    timeLabel_->setText(QStringLiteral("用时 %1").arg(theme::formatMs(ms)));
}

void SinglePage::onMoveRequested(int dir) {
    if (finished_ || level_.maze.rows() <= 0) return;
    if (autoWalking_) stopAuto();  // 手动接管：先停自动走

    const long long now = theme::nowMs();
    if (!started_) {
        session_.start(now);  // 首次按下方向键开始计时
        started_ = true;
    }

    const core::MoveResult res = session_.tryMove(0, static_cast<core::Dir>(dir), now);
    switch (res.status) {
        case core::MoveResult::Status::Ok:
            if (res.trapTriggered) setStatus(QStringLiteral("踩到陷阱，眩晕 1.5 秒！"), true);
            else if (res.switchToggled) setStatus(QStringLiteral("踩下开关，机关状态已改变"));
            else setStatus(QStringLiteral("移动成功"));
            break;
        case core::MoveResult::Status::Blocked:
            setStatus(QStringLiteral("撞墙了，换个方向试试"), true);
            break;
        case core::MoveResult::Status::DoorClosed:
            setStatus(QStringLiteral("门还关着：先找到开关或逻辑门让电路通电"), true);
            break;
        case core::MoveResult::Status::Stunned:
            setStatus(QStringLiteral("眩晕中，暂时无法移动"), true);
            break;
        case core::MoveResult::Status::Finished:
            break;
        case core::MoveResult::Status::NotRunning:
            break;
        case core::MoveResult::Status::BadPlayer:
            break;
    }

    refreshMarks();
    refreshHud();
    if (res.finished || session_.phase() == core::GameSession::Phase::Finished) {
        finishLevel();
    }
}

void SinglePage::onAutoPathClicked() {
    if (finished_ || level_.maze.rows() <= 0) return;
    if (autoWalking_) {
        stopAuto();
        setStatus(QStringLiteral("已停止自动寻路，可继续手动移动"));
        return;
    }

    const core::Pos from = session_.playerPos(0);
    const core::Pos goal = level_.maze.goal();
    const core::PathResult result = core::PathFinder::solveBfs(level_, from, goal, session_.circuit().switchMask());
    if (!result.found || result.path.size() < 2) {
        setStatus(QStringLiteral("无解：当前位置到终点没有可行路线"), true);
        return;
    }

    autoRoute_ = result.path;
    autoIndex_ = 1;  // path[0] 是当前站位
    autoWalking_ = true;
    autoPath_ = true;
    const long long now = theme::nowMs();
    if (!started_) {
        session_.start(now);
        started_ = true;
    }
    nextAutoStepMs_ = now;  // 下一 tick 立即走第一步
    view_->setPath(autoRoute_);
    autoBtn_->setText(QStringLiteral("停止寻路"));
    if (result.trapsAllowed) {
        setStatus(QStringLiteral("绕开陷阱无解，将穿过陷阱（自动寻路中，可随时停止）"));
    } else {
        setStatus(QStringLiteral("自动寻路中…（再次点击可停止）"));
    }
}

void SinglePage::onTick() {
    if (level_.maze.rows() <= 0) return;
    const long long now = theme::nowMs();

    if (autoWalking_ && !finished_) {
        const bool stunned = session_.stunRemainMs(0, now) > 0;
        if (!stunned && now >= nextAutoStepMs_) {
            if (autoIndex_ < autoRoute_.size()) {
                const core::Pos cur = session_.playerPos(0);
                const int dir = dirBetween(cur, autoRoute_[autoIndex_]);
                if (dir < 0) {
                    stopAuto();
                    setStatus(QStringLiteral("自动寻路路线与当前位置不符，已停止"), true);
                } else {
                    const core::MoveResult res = session_.tryMove(0, static_cast<core::Dir>(dir), now);
                    if (res.status == core::MoveResult::Status::Ok) {
                        ++autoIndex_;
                        nextAutoStepMs_ = now + kAutoStepMs;
                        if (res.trapTriggered) setStatus(QStringLiteral("踩到陷阱，眩晕 1.5 秒！自动寻路等待中…"), true);
                        else if (res.switchToggled) setStatus(QStringLiteral("踩下开关，电路状态已更新"));
                        if (res.finished || session_.phase() == core::GameSession::Phase::Finished) {
                            finishLevel();
                        }
                    } else if (res.status == core::MoveResult::Status::Stunned) {
                        // 还在眩晕：继续等待
                    } else {
                        stopAuto();
                        setStatus(QStringLiteral("自动寻路被挡住（门关着或路线已变化），已停止"), true);
                    }
                }
            } else {
                stopAuto();  // 走到路径末尾仍未结束（理论上不会发生）
            }
        }
    }

    refreshMarks();
    refreshHud();
}

void SinglePage::finishLevel() {
    if (finished_) return;
    finished_ = true;
    stopAuto();
    autoBtn_->setEnabled(false);
    autoBtn_->setText(QStringLiteral("已通关"));

    const long long now = theme::nowMs();
    const long long elapsed = session_.elapsedMs(now);
    const int steps = session_.stepsOf(0);

    bool newBest = false;
    if (!autoPath_ && (!hasBest_ || elapsed < bestMs_)) {
        newBest = true;
        bestMs_ = elapsed;
        hasBest_ = true;
    }
    if (hasBest_) bestLabel_->setText(QStringLiteral("最佳纪录 %1").arg(theme::formatMs(bestMs_)));

    // 写历史记录（自动寻路通关也记一条，但带 autoPath 标记，不计入最佳与排行）
    persist::GameRecord rec;
    rec.time = persist::nowString();
    rec.levelId = levelId_;
    rec.levelName = level_.maze.name();
    rec.mode = "single";
    rec.result = "win";
    rec.steps = steps;
    rec.timeMs = elapsed;
    rec.autoPath = autoPath_;
    std::string err;
    const bool saved = persist::appendRecord("data/records.csv", rec, &err);

    QString text = QStringLiteral("通关！用时 %1 · 步数 %2").arg(theme::formatMs(elapsed)).arg(steps);
    if (autoPath_) text += QStringLiteral("（使用了自动寻路，不计入最佳纪录与排行）");
    else if (newBest) text += QStringLiteral(" · 新纪录！");
    if (!saved) text += QStringLiteral("（成绩写入失败：%1）").arg(QString::fromStdString(err));

    resultLabel_->setText(text);
    resultLabel_->setStyleSheet(saved ? QStringLiteral("background:#DCFCE7;color:#166534;border-radius:8px;padding:8px;font-weight:600;")
                                      : QStringLiteral("background:#FEF3C7;color:#92400E;border-radius:8px;padding:8px;font-weight:600;"));
    resultLabel_->show();
    setStatus(QStringLiteral("本关已通关，可点「重新开始」再挑战"));

    refreshHud();
    emit levelCompleted(levelId_, steps, elapsed);
}

void SinglePage::onRestartClicked() {
    if (level_.maze.rows() <= 0) return;
    stopAuto();
    level_.circuit.reset();
    session_.reset(level_, 1);

    started_ = false;
    finished_ = false;
    autoPath_ = false;
    autoRoute_.clear();
    autoIndex_ = 0;
    nextAutoStepMs_ = 0;

    resultLabel_->hide();
    restartBtn_->setEnabled(true);
    autoBtn_->setEnabled(true);
    autoBtn_->setText(QStringLiteral("一键寻路"));
    setStatus(QStringLiteral("已重新开始：按方向键 / WASD 移动，或点「一键寻路」"));

    view_->clearMaze();
    view_->setLevel(level_);
    view_->setPath({});
    view_->setVisited({});
    refreshMarks();
    refreshHud();
    view_->setFocus();
}
