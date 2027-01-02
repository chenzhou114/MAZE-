#pragma once
// A 组 · 对局状态机：单人和联机（房主裁判）共用同一套移动/陷阱/开关/门/胜负规则

#include <vector>

#include "core/Level.h"

namespace core {

class GameSession {
public:
    enum class Phase { Ready, Running, Finished };

    GameSession() = default;

    // 重置到未开始状态：电路开关全部复位为 OFF，陷阱全部恢复
    void reset(const GameLevel& level, int numPlayers = 2);

    const GameLevel& level() const { return level_; }
    const Maze& maze() const { return level_.maze; }
    const Circuit& circuit() const { return level_.circuit; }
    int numPlayers() const { return numPlayers_; }
    Phase phase() const { return phase_; }
    int switchMask() const { return level_.circuit.switchMask(); }

    void start(long long nowMs);
    void abort();

    // 某玩家向 dir 移动一格。时间判定（眩晕/用时）使用调用方传入的 nowMs
    // 规则：门在信号为 0 时不可进入；踩上开关 K 立即翻转电路；激活且未消耗的陷阱触发眩晕并消失
    MoveResult tryMove(int player, Dir dir, long long nowMs);

    int winner() const { return winner_; }
    long long startMs() const { return startMs_; }
    long long finishMs() const { return finishMs_; }
    long long elapsedMs(long long nowMs) const;

    Pos playerPos(int p) const { return pos_[p]; }
    int stepsOf(int p) const { return steps_[p]; }
    long long stunRemainMs(int p, long long nowMs) const;
    bool trapConsumed(Pos p) const;

    std::vector<Pos> consumedTraps() const { return consumed_; }
    void applyConsumedTraps(const std::vector<Pos>& list);  // 加入方镜像状态用

private:
    GameLevel level_;
    int numPlayers_ = 2;
    Phase phase_ = Phase::Ready;
    Pos pos_[2];
    int steps_[2] = {0, 0};
    long long stunUntil_[2] = {0, 0};
    long long startMs_ = 0;
    long long finishMs_ = 0;
    int winner_ = -1;
    std::vector<Pos> consumed_;
};

}  // namespace core
