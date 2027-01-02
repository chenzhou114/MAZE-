#include "core/Circuit.h"

#include <queue>

namespace core {

namespace {

std::string posText(Pos p) {
    return "(" + std::to_string(p.r) + "," + std::to_string(p.c) + ")";
}

int gateInputCount(Cell c) {
    return (c == Cell::GateNot) ? 1 : 2;
}

}  // namespace

void Circuit::clear() {
    wires_.clear();
    rows_ = cols_ = n_ = 0;
    valid_ = false;
    kind_.clear();
    switches_.clear();
    gates_.clear();
    gateOrder_.clear();
    devices_.clear();
    incoming_.clear();
    currentMask_ = 0;
    currentSignals_.clear();
}

bool Circuit::addWire(Pos from, Pos to, std::string& err) {
    const Wire w{from, to};
    for (const Wire& old : wires_) {
        if (old == w) {
            err = "重复连线：" + posText(from) + " -> " + posText(to);
            return false;
        }
    }
    wires_.push_back(w);
    valid_ = false;
    return true;
}

bool Circuit::validate(const Maze& maze, std::string& err) {
    valid_ = false;
    rows_ = maze.rows();
    cols_ = maze.cols();
    n_ = rows_ * cols_;
    kind_.assign(static_cast<size_t>(n_), 0);
    switches_.clear();
    gates_.clear();
    gateOrder_.clear();
    devices_.clear();
    incoming_.assign(static_cast<size_t>(n_), {});
    currentMask_ = 0;
    currentSignals_.clear();

    if (n_ <= 0) {
        err = "迷宫为空，无法建立电路";
        return false;
    }

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            const int idx = r * cols_ + c;
            const Cell cell = maze.at(r, c);
            kind_[static_cast<size_t>(idx)] = static_cast<std::uint8_t>(cell);
            if (cell == Cell::Switch) switches_.push_back(idx);
            if (isGate(cell)) gates_.push_back(idx);
            if (cell == Cell::Door || cell == Cell::Trap) devices_.push_back(idx);
        }
    }

    if (static_cast<int>(switches_.size()) > kMaxSwitches) {
        err = "开关数量超过上限（最多 " + std::to_string(kMaxSwitches) + " 个，当前 " +
              std::to_string(switches_.size()) + " 个）";
        return false;
    }

    for (const Wire& w : wires_) {
        if (!maze.inBounds(w.from)) {
            err = "连线起点越界：" + posText(w.from);
            return false;
        }
        if (!maze.inBounds(w.to)) {
            err = "连线终点越界：" + posText(w.to);
            return false;
        }
        if (w.from == w.to) {
            err = "连线起点与终点不能相同：" + posText(w.from);
            return false;
        }
        const Cell fromCell = static_cast<Cell>(kind_[static_cast<size_t>(maze.indexOf(w.from))]);
        const Cell toCell = static_cast<Cell>(kind_[static_cast<size_t>(maze.indexOf(w.to))]);
        if (!isSignalSource(fromCell)) {
            err = "连线起点" + posText(w.from) + "必须是开关 K 或逻辑门（& | ! ^）";
            return false;
        }
        if (!(isGate(toCell) || toCell == Cell::Door || toCell == Cell::Trap)) {
            err = "连线终点" + posText(w.to) + "必须是逻辑门、门 D 或陷阱 T";
            return false;
        }
        incoming_[static_cast<size_t>(maze.indexOf(w.to))].push_back(maze.indexOf(w.from));
    }

    // 逻辑门输入个数
    for (int g : gates_) {
        const Cell k = static_cast<Cell>(kind_[static_cast<size_t>(g)]);
        const int need = gateInputCount(k);
        const int have = static_cast<int>(incoming_[static_cast<size_t>(g)].size());
        if (have != need) {
            const Pos p = maze.posOf(g);
            const char* name = (k == Cell::GateAnd) ? "与门 &"
                             : (k == Cell::GateOr)  ? "或门 |"
                             : (k == Cell::GateNot) ? "非门 !"
                                                    : "异或门 ^";
            err = std::string("逻辑门 ") + name + " " + posText(p) + " 需要 " + std::to_string(need) +
                  " 条输入连线，当前 " + std::to_string(have) + " 条";
            return false;
        }
    }

    // 每扇门必须有控制器；陷阱可以没有（=常驻陷阱）
    for (int d : devices_) {
        const Cell k = static_cast<Cell>(kind_[static_cast<size_t>(d)]);
        if (k == Cell::Door && incoming_[static_cast<size_t>(d)].empty()) {
            err = "门 D " + posText(maze.posOf(d)) + " 没有连线控制器（门必须由开关或逻辑门控制）";
            return false;
        }
    }

    // 逻辑门之间的环检测（Kahn 拓扑排序）；开关是纯信号源不可能成环
    std::vector<int> indeg(static_cast<size_t>(n_), 0);
    std::vector<std::vector<int>> gateOut(static_cast<size_t>(n_));
    for (int g : gates_) {
        for (int src : incoming_[static_cast<size_t>(g)]) {
            if (isGate(static_cast<Cell>(kind_[static_cast<size_t>(src)]))) {
                gateOut[static_cast<size_t>(src)].push_back(g);
                ++indeg[static_cast<size_t>(g)];
            }
        }
    }
    std::queue<int> q;
    for (int g : gates_)
        if (indeg[static_cast<size_t>(g)] == 0) q.push(g);
    while (!q.empty()) {
        const int cur = q.front();
        q.pop();
        gateOrder_.push_back(cur);
        for (int nxt : gateOut[static_cast<size_t>(cur)]) {
            if (--indeg[static_cast<size_t>(nxt)] == 0) q.push(nxt);
        }
    }
    if (gateOrder_.size() != gates_.size()) {
        err = "逻辑电路存在环路，无法求值";
        return false;
    }

    valid_ = true;
    reset();
    return true;
}

int Circuit::switchMask() const {
    const int k = switchCount();
    return k == 0 ? 0 : (currentMask_ & ((1 << k) - 1));
}

bool Circuit::setSwitchMask(int mask) {
    const int k = switchCount();
    const int limit = (k == 0) ? 1 : (1 << k);
    if (mask < 0 || mask >= limit) return false;
    currentMask_ = mask;
    evaluateSignals(currentMask_, currentSignals_);
    return true;
}

void Circuit::reset() {
    currentMask_ = 0;
    if (valid_) evaluateSignals(0, currentSignals_);
}

int Circuit::switchBitAt(Pos p) const {
    if (!valid_) return -1;
    if (p.r < 0 || p.c < 0 || p.r >= rows_ || p.c >= cols_) return -1;
    const int idx = p.r * cols_ + p.c;
    for (size_t i = 0; i < switches_.size(); ++i)
        if (switches_[i] == idx) return static_cast<int>(i);
    return -1;
}

bool Circuit::toggleSwitch(Pos p) {
    const int bit = switchBitAt(p);
    if (bit < 0) return false;
    currentMask_ ^= (1 << bit);
    evaluateSignals(currentMask_, currentSignals_);
    return true;
}

std::vector<Pos> Circuit::switchPositions() const {
    std::vector<Pos> out;
    out.reserve(switches_.size());
    for (int idx : switches_) out.push_back(Pos{idx / cols_, idx % cols_});
    return out;
}

bool Circuit::signalAt(Pos p) const {
    if (!valid_ || p.r < 0 || p.c < 0 || p.r >= rows_ || p.c >= cols_) return false;
    const int idx = p.r * cols_ + p.c;
    if (static_cast<int>(currentSignals_.size()) != n_) return false;
    return currentSignals_[static_cast<size_t>(idx)] != 0;
}

void Circuit::evaluateSignals(int mask, std::vector<std::uint8_t>& out) const {
    out.assign(static_cast<size_t>(n_), 0);
    if (!valid_) return;

    // 1) 开关：bit i -> 第 i 个开关
    for (size_t i = 0; i < switches_.size(); ++i) {
        out[static_cast<size_t>(switches_[i])] = ((mask >> i) & 1) ? 1 : 0;
    }

    // 2) 逻辑门按拓扑序求值
    auto sig = [&](int src) -> bool {
        return src >= 0 && src < n_ && out[static_cast<size_t>(src)] != 0;
    };
    for (int g : gateOrder_) {
        const Cell k = static_cast<Cell>(kind_[static_cast<size_t>(g)]);
        const std::vector<int>& ins = incoming_[static_cast<size_t>(g)];
        bool r = false;
        switch (k) {
            case Cell::GateAnd: r = sig(ins[0]) && sig(ins[1]); break;
            case Cell::GateOr:  r = sig(ins[0]) || sig(ins[1]); break;
            case Cell::GateXor: r = sig(ins[0]) != sig(ins[1]); break;
            case Cell::GateNot: r = !sig(ins[0]); break;
            default: break;
        }
        out[static_cast<size_t>(g)] = r ? 1 : 0;
    }

    // 3) 受控装置：多个输入按“或”处理；没有控制线的陷阱常驻激活
    for (int d : devices_) {
        const Cell k = static_cast<Cell>(kind_[static_cast<size_t>(d)]);
        const std::vector<int>& ins = incoming_[static_cast<size_t>(d)];
        if (k == Cell::Trap && ins.empty()) {
            out[static_cast<size_t>(d)] = 1;
            continue;
        }
        bool any = false;
        for (int src : ins) {
            if (sig(src)) {
                any = true;
                break;
            }
        }
        out[static_cast<size_t>(d)] = any ? 1 : 0;
    }
}

}  // namespace core
