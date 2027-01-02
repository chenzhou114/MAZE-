#include "core/MapGenerator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <random>
#include <vector>

#include "core/PathFinder.h"

namespace core {

namespace {

int toOdd(int v, int minimum) {
    if (v < minimum) v = minimum;
    if (v % 2 == 0) ++v;
    return v;
}

int manhattan(Pos a, Pos b) {
    return std::abs(a.r - b.r) + std::abs(a.c - b.c);
}

}  // namespace

GameLevel MapGenerator::generate(int rows, int cols, int trapCount, std::uint32_t seed, std::string* err) {
    rows = toOdd(rows, 7);
    cols = toOdd(cols, 7);
    if (rows > 101 || cols > 101) {
        if (err) *err = "迷宫尺寸过大（最大 101x101）";
        return GameLevel();
    }
    if (trapCount < 0) trapCount = 0;

    std::mt19937 rng(seed);

    // ============ 1) DFS 回溯挖通道 ============
    Maze base(rows, cols, Cell::Wall);
    {
        struct Frame { int r, c; };
        std::vector<char> visited(static_cast<size_t>(rows) * cols, 0);
        std::vector<Frame> stack;
        stack.push_back(Frame{1, 1});
        visited[static_cast<size_t>(1) * cols + 1] = 1;
        base.set(1, 1, Cell::Path);

        std::array<int, 4> dirs = {0, 1, 2, 3};
        while (!stack.empty()) {
            Frame& top = stack.back();
            std::shuffle(dirs.begin(), dirs.end(), rng);
            bool moved = false;
            for (int d : dirs) {
                const int nr = top.r + kDr[d] * 2;
                const int nc = top.c + kDc[d] * 2;
                if (nr <= 0 || nc <= 0 || nr >= rows - 1 || nc >= cols - 1) continue;
                if (visited[static_cast<size_t>(nr) * cols + nc]) continue;
                base.set(top.r + kDr[d], top.c + kDc[d], Cell::Path);
                base.set(nr, nc, Cell::Path);
                visited[static_cast<size_t>(nr) * cols + nc] = 1;
                stack.push_back(Frame{nr, nc});
                moved = true;
                break;
            }
            if (!moved) stack.pop_back();
        }
    }

    // 随机拆少量墙形成环路
    for (int r = 1; r < rows - 1; ++r) {
        for (int c = 1; c < cols - 1; ++c) {
            if (base.at(r, c) != Cell::Wall) continue;
            const bool horizCorridor = (r % 2 == 0 && c % 2 == 1);
            const bool vertCorridor = (r % 2 == 1 && c % 2 == 0);
            if (!horizCorridor && !vertCorridor) continue;
            if (std::uniform_int_distribution<int>(0, 99)(rng) < 8) base.set(r, c, Cell::Path);
        }
    }

    // 起点取一个角，终点取 BFS 最远通路格（保证基础迷宫连通）
    const std::vector<Pos> corners = {Pos{1, 1}, Pos{1, cols - 2}, Pos{rows - 2, 1}, Pos{rows - 2, cols - 2}};
    const Pos start = corners[std::uniform_int_distribution<size_t>(0, corners.size() - 1)(rng)];
    {
        std::vector<int> dist(static_cast<size_t>(rows) * cols, -1);
        std::queue<int> q;
        const int startIdx = start.r * cols + start.c;
        dist[static_cast<size_t>(startIdx)] = 0;
        q.push(startIdx);
        int farIdx = startIdx;
        while (!q.empty()) {
            const int cur = q.front();
            q.pop();
            if (dist[static_cast<size_t>(cur)] > dist[static_cast<size_t>(farIdx)]) farIdx = cur;
            const Pos p = base.posOf(cur);
            for (int d = 0; d < 4; ++d) {
                const int nr = p.r + kDr[d];
                const int nc = p.c + kDc[d];
                if (!base.inBounds(nr, nc)) continue;
                const int nIdx = nr * cols + nc;
                if (base.at(nr, nc) == Cell::Wall || dist[static_cast<size_t>(nIdx)] != -1) continue;
                dist[static_cast<size_t>(nIdx)] = dist[static_cast<size_t>(cur)] + 1;
                q.push(nIdx);
            }
        }
        const Pos goal = base.posOf(farIdx);
        base.set(start, Cell::Start);
        base.set(goal, Cell::End);
    }

    // ============ 2) 随机放置机关 + 校验有解，最多尝试若干次 ============
    const int maxAttempts = 48;
    const std::array<Cell, 4> gateKinds = {Cell::GateAnd, Cell::GateOr, Cell::GateNot, Cell::GateXor};

    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        GameLevel lv;
        lv.maze = base;
        lv.circuit.clear();
        bool bad = false;

        std::vector<char> used(static_cast<size_t>(rows) * cols, 0);
        auto pickCell = [&](int minStartDist, bool avoidGoalAdj) -> int {
            std::vector<int> cand;
            for (int r = 1; r < rows - 1; ++r) {
                for (int c = 1; c < cols - 1; ++c) {
                    if (lv.maze.at(r, c) != Cell::Path) continue;
                    const int idx = r * cols + c;
                    if (used[static_cast<size_t>(idx)]) continue;
                    const Pos p{r, c};
                    if (minStartDist > 0 && manhattan(p, start) < minStartDist) continue;
                    if (avoidGoalAdj && manhattan(p, lv.maze.goal()) <= 1) continue;
                    cand.push_back(idx);
                }
            }
            if (cand.empty()) return -1;
            const int pick = cand[static_cast<size_t>(std::uniform_int_distribution<int>(0, static_cast<int>(cand.size()) - 1)(rng))];
            used[static_cast<size_t>(pick)] = 1;
            return pick;
        };

        // 2.1 开关 2~3 个
        const int wantSwitches = 2 + static_cast<int>(rng() % 2);
        std::vector<int> switchCells;
        for (int i = 0; i < wantSwitches; ++i) {
            const int idx = pickCell(1, false);
            if (idx < 0) { bad = true; break; }
            switchCells.push_back(idx);
            lv.maze.set(lv.maze.posOf(idx), Cell::Switch);
        }
        if (bad) continue;

        // 2.2 逻辑门 1~2 个
        struct GateInfo { int cell; Cell kind; };
        std::vector<GateInfo> gates;
        const int wantGates = 1 + static_cast<int>(rng() % 2);
        for (int i = 0; i < wantGates; ++i) {
            const int idx = pickCell(1, false);
            if (idx < 0) break;
            const Cell kind = gateKinds[static_cast<size_t>(rng() % gateKinds.size())];
            lv.maze.set(lv.maze.posOf(idx), kind);
            gates.push_back(GateInfo{idx, kind});
        }
        if (gates.empty()) continue;

        // 2.3 门 1~2 扇（离起点至少 2 格）
        const int wantDoors = 1 + static_cast<int>(rng() % 2);
        std::vector<int> doorCells;
        for (int i = 0; i < wantDoors; ++i) {
            const int idx = pickCell(2, false);
            if (idx < 0) break;
            doorCells.push_back(idx);
            lv.maze.set(lv.maze.posOf(idx), Cell::Door);
        }
        if (doorCells.empty()) continue;

        // 2.4 陷阱 trapCount 个（离起点至少 3 格、不贴终点）
        std::vector<int> trapCells;
        for (int i = 0; i < trapCount; ++i) {
            const int idx = pickCell(3, true);
            if (idx < 0) break;
            trapCells.push_back(idx);
            lv.maze.set(lv.maze.posOf(idx), Cell::Trap);
        }
        if (static_cast<int>(trapCells.size()) != trapCount) continue;  // 放不下就换一次

        // 2.5 接线：开关/逻辑门 → 逻辑门 → 门 / 动态陷阱
        std::vector<int> sources = switchCells;
        auto wire = [&](int srcCell, int dstCell) -> bool {
            std::string e;
            return lv.circuit.addWire(lv.maze.posOf(srcCell), lv.maze.posOf(dstCell), e);
        };

        for (const GateInfo& g : gates) {
            const int need = (g.kind == Cell::GateNot) ? 1 : 2;
            std::vector<int> cand = sources;
            std::shuffle(cand.begin(), cand.end(), rng);
            if (static_cast<int>(cand.size()) < need) { bad = true; break; }
            for (int i = 0; i < need; ++i) {
                if (!wire(cand[static_cast<size_t>(i)], g.cell)) { bad = true; break; }
            }
            if (bad) break;
            sources.push_back(g.cell);  // 这个逻辑门的输出也可以继续作为输入/控制器
        }
        if (bad) continue;

        // 门：优先让逻辑门控制（让逻辑解密真正有意义），否则开关直连
        for (int d : doorCells) {
            int src = -1;
            if (!gates.empty() && (rng() % 100) < 70) {
                src = gates[static_cast<size_t>(rng() % gates.size())].cell;
            } else {
                src = sources[static_cast<size_t>(rng() % sources.size())];
            }
            // 30% 的概率再接一个控制源（多源按“或”处理）
            if ((rng() % 100) < 30 && sources.size() >= 2) {
                int other = sources[static_cast<size_t>(rng() % sources.size())];
                if (other != src) wire(other, d);
            }
            if (!wire(src, d)) { bad = true; break; }
        }
        if (bad) continue;

        // 陷阱：部分动态（由电路控制出现/消失），其余保持常驻（无连线）
        if (!trapCells.empty()) {
            const int dynCount = std::min<int>(static_cast<int>(trapCells.size()),
                                               1 + static_cast<int>(rng() % 2));
            std::vector<int> order = trapCells;
            std::shuffle(order.begin(), order.end(), rng);
            for (int i = 0; i < dynCount; ++i) {
                const int src = sources[static_cast<size_t>(rng() % sources.size())];
                if (!wire(src, order[static_cast<size_t>(i)])) { bad = true; break; }
            }
            if (bad) continue;
        }

        std::string verr;
        if (!lv.circuit.validate(lv.maze, verr)) continue;

        // 2.6 用状态图 BFS 验证一定有解（含开关/门/逻辑门）；有解才收下
        const PathResult pr = PathFinder::solveBfs(lv, lv.maze.start(), lv.maze.goal(), 0);
        if (!pr.found) continue;

        lv.maze.setName("随机迷宫");
        return lv;
    }

    // ============ 3) 保底方案：基础连通迷宫 + 常驻陷阱（无门），必定有解 ============
    GameLevel fallback;
    fallback.maze = base;
    std::vector<Pos> cand;
    for (int r = 1; r < rows - 1; ++r) {
        for (int c = 1; c < cols - 1; ++c) {
            const Pos p{r, c};
            if (fallback.maze.at(p) != Cell::Path) continue;
            if (manhattan(p, start) < 3) continue;
            if (manhattan(p, fallback.maze.goal()) <= 1) continue;
            cand.push_back(p);
        }
    }
    std::shuffle(cand.begin(), cand.end(), rng);
    const int n = std::min<int>(trapCount, static_cast<int>(cand.size()));
    for (int i = 0; i < n; ++i) fallback.maze.set(cand[static_cast<size_t>(i)], Cell::Trap);
    std::string verr;
    fallback.circuit.validate(fallback.maze, verr);  // 空电路 + 常驻陷阱，必然成功
    fallback.circuit.reset();
    fallback.maze.setName("随机迷宫");
    return fallback;
}

}  // namespace core
