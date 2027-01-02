#include "core/GameSession.h"

namespace core {

void GameSession::reset(const GameLevel& level, int numPlayers) {
    level_ = level;
    level_.circuit.reset();  // 所有开关复位为 OFF，重新求值（门关、动态陷阱未激活）
    numPlayers_ = (numPlayers == 1) ? 1 : 2;
    phase_ = Phase::Ready;
    const Pos s = level_.maze.start();
    pos_[0] = s;
    pos_[1] = s;
    steps_[0] = steps_[1] = 0;
    stunUntil_[0] = stunUntil_[1] = 0;
    startMs_ = 0;
    finishMs_ = 0;
    winner_ = -1;
    consumed_.clear();
}

void GameSession::start(long long nowMs) {
    if (phase_ != Phase::Ready) return;
    phase_ = Phase::Running;
    startMs_ = nowMs;
    finishMs_ = 0;
}

void GameSession::abort() {
    if (phase_ == Phase::Running) phase_ = Phase::Finished;
}

MoveResult GameSession::tryMove(int player, Dir dir, long long nowMs) {
    MoveResult r;
    if (player < 0 || player >= numPlayers_) {
        r.status = MoveResult::Status::BadPlayer;
        return r;
    }
    if (phase_ == Phase::Ready) {
        r.status = MoveResult::Status::NotRunning;
        return r;
    }
    if (phase_ == Phase::Finished) {
        r.status = MoveResult::Status::Finished;
        r.winner = winner_;
        return r;
    }
    if (nowMs < stunUntil_[player]) {
        r.status = MoveResult::Status::Stunned;
        return r;
    }

    const int d = static_cast<int>(dir);
    const Pos cur = pos_[player];
    const int nr = cur.r + kDr[d];
    const int nc = cur.c + kDc[d];
    if (!level_.maze.inBounds(nr, nc)) {
        r.status = MoveResult::Status::Blocked;
        return r;
    }
    const Cell target = level_.maze.at(nr, nc);
    if (target == Cell::Wall) {
        r.status = MoveResult::Status::Blocked;
        return r;
    }
    const Pos np{nr, nc};
    // 关着的门不可进入（站在已关闭门格上的玩家仍可离开，不会被困死）
    if (target == Cell::Door && !level_.circuit.signalAt(np)) {
        r.status = MoveResult::Status::DoorClosed;
        return r;
    }

    // 成功移动一格
    r.status = MoveResult::Status::Ok;
    pos_[player] = np;
    ++steps_[player];

    // 开关：踩上去翻转电路（门/陷阱/逻辑门立即重新求值）
    if (target == Cell::Switch) {
        level_.circuit.toggleSwitch(np);
        r.switchToggled = true;
    }

    // 陷阱：必须当前处于激活状态（常驻陷阱恒激活；受控陷阱看电路信号），且是一次性的
    if (target == Cell::Trap && level_.circuit.signalAt(np) && !trapConsumed(np)) {
        consumed_.push_back(np);
        stunUntil_[player] = nowMs + kTrapStunMs;
        r.trapTriggered = true;
    }

    // 到达终点
    if (target == Cell::End) {
        phase_ = Phase::Finished;
        winner_ = player;
        finishMs_ = nowMs;
        r.finished = true;
        r.winner = player;
    }
    return r;
}

long long GameSession::elapsedMs(long long nowMs) const {
    if (phase_ == Phase::Ready) return 0;
    if (phase_ == Phase::Running) return nowMs > startMs_ ? nowMs - startMs_ : 0;
    return finishMs_ > startMs_ ? finishMs_ - startMs_ : 0;
}

long long GameSession::stunRemainMs(int p, long long nowMs) const {
    if (p < 0 || p >= numPlayers_) return 0;
    return nowMs < stunUntil_[p] ? stunUntil_[p] - nowMs : 0;
}

bool GameSession::trapConsumed(Pos p) const {
    for (const Pos& c : consumed_)
        if (c == p) return true;
    return false;
}

void GameSession::applyConsumedTraps(const std::vector<Pos>& list) {
    consumed_ = list;
}

}  // namespace core
