#pragma once
// A 组 · 公共基础类型：格子、坐标、方向、移动结果

#include <cstdint>
#include <string>

namespace core {

enum class Cell : std::uint8_t {
    Path    = 0,   // 通路 .
    Wall    = 1,   // 障碍 #
    Start   = 2,   // 起点 S
    End     = 3,   // 终点 E
    Trap    = 4,   // 陷阱 T（无连线=常驻；有连线=由电路控制出现/消失）
    Switch  = 5,   // 开关 K（踩上去切换开/关）
    Door    = 6,   // 门 D（通电=开，断电=关）
    GateAnd = 7,   // 与门 &
    GateOr  = 8,   // 或门 |
    GateNot = 9,   // 非门 !
    GateXor = 10   // 异或门 ^
};

inline bool isGate(Cell c) {
    return c >= Cell::GateAnd && c <= Cell::GateXor;
}

inline bool isSignalSource(Cell c) {
    return c == Cell::Switch || isGate(c);
}

struct Pos {
    int r = -1;
    int c = -1;
    bool operator==(const Pos& o) const { return r == o.r && c == o.c; }
    bool operator!=(const Pos& o) const { return !(*this == o); }
};

enum class Dir : int {
    Up = 0,     // 上 (-1, 0)
    Right = 1,  // 右 (0, +1)
    Down = 2,   // 下 (+1, 0)
    Left = 3    // 左 (0, -1)
};

inline constexpr int kDr[4] = {-1, 0, 1, 0};
inline constexpr int kDc[4] = {0, 1, 0, -1};

inline constexpr long long kTrapStunMs = 1500;  // 踩中陷阱后眩晕时长（毫秒）

inline char cellChar(Cell c) {
    switch (c) {
        case Cell::Path:    return '.';
        case Cell::Wall:    return '#';
        case Cell::Start:   return 'S';
        case Cell::End:     return 'E';
        case Cell::Trap:    return 'T';
        case Cell::Switch:  return 'K';
        case Cell::Door:    return 'D';
        case Cell::GateAnd: return '&';
        case Cell::GateOr:  return '|';
        case Cell::GateNot: return '!';
        case Cell::GateXor: return '^';
    }
    return '#';
}

inline bool parseCellChar(char ch, Cell& out) {
    switch (ch) {
        case '.': out = Cell::Path;    return true;
        case '#': out = Cell::Wall;    return true;
        case 'S': out = Cell::Start;   return true;
        case 'E': out = Cell::End;     return true;
        case 'T': out = Cell::Trap;    return true;
        case 'K': out = Cell::Switch;  return true;
        case 'D': out = Cell::Door;    return true;
        case '&': out = Cell::GateAnd; return true;
        case '|': out = Cell::GateOr;  return true;
        case '!': out = Cell::GateNot; return true;
        case '^': out = Cell::GateXor; return true;
        default:  return false;
    }
}

// GameSession::tryMove 的返回结果
struct MoveResult {
    enum class Status {
        Ok,          // 移动成功
        BadPlayer,   // 玩家编号非法
        NotRunning,  // 对局尚未开始
        Finished,    // 对局已结束
        Stunned,     // 眩晕中，不能移动
        Blocked,     // 撞墙或越界
        DoorClosed   // 目标格是关着的门
    };
    Status status = Status::Blocked;
    bool trapTriggered = false;  // 这一步踩中了尚未触发、且当前激活的陷阱
    bool switchToggled = false;  // 这一步踩到了开关并翻转了电路
    bool finished = false;       // 这一步到达了终点
    int winner = -1;             // 结束时获胜玩家，-1 表示尚未结束

    bool ok() const { return status == Status::Ok; }
};

}  // namespace core
