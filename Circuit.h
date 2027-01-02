#pragma once
// A 组 · 红石电路：开关(信号源) → 连线 → 逻辑门(AND/OR/NOT/XOR) → 门/陷阱(受控装置)
// 所有开关初始 OFF；踩到开关 K 翻转其状态，整张电路立即重新求值。
// 纯函数 evaluateSignals(mask, out) 让寻路可以在「格子+开关组合」的状态图上做 BFS/DFS。

#include <cstdint>
#include <string>
#include <vector>

#include "core/Maze.h"

namespace core {

struct Wire {
    Pos from;  // 信号起点：开关或逻辑门
    Pos to;    // 信号终点：逻辑门、门或陷阱
    bool operator==(const Wire& o) const { return from == o.from && to == o.to; }
};

class Circuit {
public:
    static constexpr int kMaxSwitches = 8;

    void clear();

    // 添加一条有向连线（暂不校验端点类型，validate() 时统一校验）
    bool addWire(Pos from, Pos to, std::string& err);
    const std::vector<Wire>& wires() const { return wires_; }

    // 校验并建立拓扑：连线端点类型、逻辑门输入个数（NOT=1，其余=2）、
    // 每扇门至少一个控制源、开关数量上限、电路无环
    bool validate(const Maze& maze, std::string& err);
    bool valid() const { return valid_; }

    int rows() const { return rows_; }
    int cols() const { return cols_; }

    // ---------- 开关状态（运行时） ----------
    void reset();                          // 所有开关复位为 OFF 并重新求值
    int switchCount() const { return static_cast<int>(switches_.size()); }
    int switchMask() const;
    bool setSwitchMask(int mask);          // 给联机加入方镜像房主状态用
    bool toggleSwitch(Pos p);              // 踩到开关：翻转并重新求值
    int switchBitAt(Pos p) const;          // 开关对应 bit（0..k-1），不是开关返回 -1
    bool isSwitch(Pos p) const { return switchBitAt(p) >= 0; }
    std::vector<Pos> switchPositions() const;

    // ---------- 信号 ----------
    // 当前状态下某格的信号：开关=开/关，门=开/关，陷阱=激活/未激活，逻辑门=输出
    bool signalAt(Pos p) const;
    const std::vector<std::uint8_t>& signalValues() const { return currentSignals_; }

    // 纯函数求值：给定开关组合 mask（bit i = 第 i 个开关，行优先顺序）
    void evaluateSignals(int mask, std::vector<std::uint8_t>& out) const;

    int nodeCount() const { return n_; }

private:
    std::vector<Wire> wires_;
    int rows_ = 0;
    int cols_ = 0;
    int n_ = 0;
    bool valid_ = false;
    std::vector<std::uint8_t> kind_;               // 每格 Cell 枚举值
    std::vector<int> switches_;                    // 开关格下标（行优先）
    std::vector<int> gates_;                       // 全部逻辑门格下标
    std::vector<int> gateOrder_;                   // 逻辑门拓扑序（输入在前）
    std::vector<int> devices_;                     // 受控装置：门 + 陷阱
    std::vector<std::vector<int>> incoming_;       // 每个格子的输入源格子下标
    int currentMask_ = 0;
    std::vector<std::uint8_t> currentSignals_;
};

}  // namespace core
