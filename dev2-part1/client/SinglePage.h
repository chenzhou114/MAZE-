#pragma once
// B 组 · 单人闯关页：手动走 / 一键寻路（逐格自动走）/ 计步计时 / 结算写记录

#include <QString>
#include <QWidget>

#include <vector>

#include "client/MazeView.h"
#include "core/GameSession.h"
#include "core/Level.h"

class QLabel;
class QPushButton;
class QTimer;

class SinglePage : public QWidget {
    Q_OBJECT
public:
    explicit SinglePage(QWidget* parent = nullptr);

    void startLevel(int levelId, const QString& name, const core::GameLevel& level);
    void stop();

signals:
    void backRequested();
    void levelCompleted(int levelId, int steps, long long elapsedMs);

private slots:
    void onTick();
    void onMoveRequested(int dir);
    void onAutoPathClicked();
    void onRestartClicked();

private:
    void stopAuto();
    void refreshMarks();
    void refreshHud();
    void finishLevel();
    void setStatus(const QString& text, bool warn = false);

    QLabel* titleLabel_ = nullptr;
    QLabel* bestLabel_ = nullptr;
    QLabel* stepsLabel_ = nullptr;
    QLabel* timeLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* resultLabel_ = nullptr;
    QPushButton* backBtn_ = nullptr;
    QPushButton* restartBtn_ = nullptr;
    QPushButton* autoBtn_ = nullptr;
    MazeView* view_ = nullptr;
    QTimer* tickTimer_ = nullptr;

    core::GameLevel level_;
    core::GameSession session_;
    int levelId_ = -1;
    QString levelName_;
    bool started_ = false;
    bool finished_ = false;
    bool hasBest_ = false;
    long long bestMs_ = 0;
    bool autoPath_ = false;             // 本局是否用过「一键寻路」（用过则不计入最佳纪录与排行）
    bool autoWalking_ = false;
    std::vector<core::Pos> autoRoute_;
    std::size_t autoIndex_ = 0;
    long long nextAutoStepMs_ = 0;
};
