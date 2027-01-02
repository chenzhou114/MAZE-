#pragma once
// B 组 · 自绘迷宫控件：只负责画（格子/连线/信号/路径/陷阱/棋子）和收方向键
// 输入不直接操作 GameSession，而是发 moveRequested(dir)，由页面决定怎么处理

#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QWidget>

#include <cstdint>
#include <vector>

#include "core/Level.h"
#include "core/Types.h"

class QPainter;

class MazeView : public QWidget {
    Q_OBJECT
public:
    // 渲染用的玩家棋子快照（不是游戏逻辑）
    struct PlayerMark {
        core::Pos pos;
        QColor color;
        QString label;
        bool stunned = false;
    };

    explicit MazeView(QWidget* parent = nullptr);

    void setLevel(const core::GameLevel& level);
    void clearMaze();
    void setSignals(const std::vector<std::uint8_t>& signals);
    void setPlayers(const std::vector<PlayerMark>& players);
    void setPath(const std::vector<core::Pos>& path);
    void setConsumedTraps(const std::vector<core::Pos>& traps);
    void setVisited(const std::vector<core::Pos>& visited);
    void setCompact(bool compact);

    bool hasMaze() const { return hasMaze_; }

    QSize sizeHint() const override { return QSize(560, 460); }
    QSize minimumSizeHint() const override { return QSize(220, 200); }

signals:
    void moveRequested(int dir);  // 0 上 1 右 2 下 3 左，与 core::Dir 一致

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QRectF cellRect(int row, int col, double inset) const;
    QPointF centerOf(core::Pos p) const;
    bool signalAt(core::Pos p) const;
    bool isConsumed(core::Pos p) const;
    bool trapVisible(core::Pos p) const;
    static QColor cellBg(core::Cell cell, bool sig);

    void drawBoard(QPainter& p);
    void drawWires(QPainter& p);
    void drawCellMarks(QPainter& p);
    void drawVisitAndPath(QPainter& p);
    void drawPlayers(QPainter& p);

    core::GameLevel level_;
    bool hasMaze_ = false;
    std::vector<std::uint8_t> signals_;
    std::vector<PlayerMark> players_;
    std::vector<core::Pos> path_;
    std::vector<core::Pos> visited_;
    std::vector<core::Pos> consumed_;
    bool compact_ = false;
    double cellPx_ = 24.0;
    QPointF origin_;
};
