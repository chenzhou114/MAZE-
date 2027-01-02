#include "core/PathFinder.h"

#include <algorithm>
#include <string>

namespace core {

namespace {

// 把无电路迷宫包装成关卡（失败也不报错：旧的地图只有 # . S E T）
GameLevel wrapMaze(const Maze& maze) {
    GameLevel lv;
    lv.maze = maze;
    std::string e;
    lv.circuit.validate(lv.maze, e);
    return lv;
}

}  // namespace

PathResult PathFinder::bfsPass(const GameLevel& level, Pos from, Pos to, int initialMask, bool allowTraps) {
    PathResult res;
    const Maze& m = level.maze;
    const Circuit& c = level.circuit;
    if (!m.inBounds(from) || !m.inBounds(to)) return res;

    const int switches = c.switchCount();
    const int maskCount = 1 << switches;
    const int initMask = initialMask & (maskCount - 1);
    const int n = m.rows() * m.cols();
    const long long total = 1LL * n * maskCount;
    if (total <= 0 || total > 20000000LL) return res;  // 规模保护

    std::vector<int> prev(static_cast<size_t>(total), -1);
    std::vector<char> visited(static_cast<size_t>(total), 0);
    std::vector<std::vector<std::uint8_t>> sigCache(static_cast<size_t>(maskCount));
    std::vector<char> sigReady(static_cast<size_t>(maskCount), 0);
    auto signalsOf = [&](int mask) -> const std::vector<std::uint8_t>& {
        if (!sigReady[static_cast<size_t>(mask)]) {
            c.evaluateSignals(mask, sigCache[static_cast<size_t>(mask)]);
            sigReady[static_cast<size_t>(mask)] = 1;
        }
        return sigCache[static_cast<size_t>(mask)];
    };

    const int startCell = m.indexOf(from);
    const int targetCell = m.indexOf(to);
    const int startState = initMask * n + startCell;

    std::vector<int> q;
    q.reserve(static_cast<size_t>(std::min<long long>(total, 4096)));
    size_t head = 0;
    visited[static_cast<size_t>(startState)] = 1;
    q.push_back(startState);
    int foundState = -1;

    while (head < q.size()) {
        const int st = q[head++];
        ++res.expanded;
        const int cell = st % n;
        const int mask = st / n;
        res.visitedOrder.push_back(m.posOf(cell));

        if (cell == targetCell) {
            foundState = st;
            break;
        }

        const std::vector<std::uint8_t>& sig = signalsOf(mask);
        const Pos p = m.posOf(cell);
        for (int d = 0; d < 4; ++d) {
            const int nr = p.r + kDr[d];
            const int nc = p.c + kDc[d];
            if (!m.inBounds(nr, nc)) continue;
            const Cell ck = m.at(nr, nc);
            if (ck == Cell::Wall) continue;
            const int nIdx = nr * m.cols() + nc;
            if (ck == Cell::Door && sig[static_cast<size_t>(nIdx)] == 0) continue;                // 关着的门
            if (ck == Cell::Trap && sig[static_cast<size_t>(nIdx)] != 0 && !allowTraps) continue; // 激活陷阱

            int nextMask = mask;
            const int bit = c.switchBitAt(Pos{nr, nc});
            if (bit >= 0) nextMask ^= (1 << bit);  // 踩上开关：翻转

            const int nst = nextMask * n + nIdx;
            if (visited[static_cast<size_t>(nst)]) continue;
            visited[static_cast<size_t>(nst)] = 1;
            prev[static_cast<size_t>(nst)] = st;
            q.push_back(nst);
        }
    }

    if (foundState >= 0) {
        std::vector<Pos> rev;
        for (int cur = foundState; cur != -1; cur = prev[static_cast<size_t>(cur)]) {
            rev.push_back(m.posOf(cur % n));
        }
        std::reverse(rev.begin(), rev.end());
        res.path = std::move(rev);
        res.found = !res.path.empty();
        res.trapsAllowed = allowTraps && res.found;
    }
    return res;
}

PathResult PathFinder::dfsPass(const GameLevel& level, Pos from, Pos to, int initialMask, bool allowTraps) {
    PathResult res;
    const Maze& m = level.maze;
    const Circuit& c = level.circuit;
    if (!m.inBounds(from) || !m.inBounds(to)) return res;

    const int switches = c.switchCount();
    const int maskCount = 1 << switches;
    const int initMask = initialMask & (maskCount - 1);
    const int n = m.rows() * m.cols();
    const long long total = 1LL * n * maskCount;
    if (total <= 0 || total > 20000000LL) return res;

    std::vector<int> prev(static_cast<size_t>(total), -1);
    std::vector<char> visited(static_cast<size_t>(total), 0);
    std::vector<std::vector<std::uint8_t>> sigCache(static_cast<size_t>(maskCount));
    std::vector<char> sigReady(static_cast<size_t>(maskCount), 0);
    auto signalsOf = [&](int mask) -> const std::vector<std::uint8_t>& {
        if (!sigReady[static_cast<size_t>(mask)]) {
            c.evaluateSignals(mask, sigCache[static_cast<size_t>(mask)]);
            sigReady[static_cast<size_t>(mask)] = 1;
        }
        return sigCache[static_cast<size_t>(mask)];
    };

    const int startCell = m.indexOf(from);
    const int targetCell = m.indexOf(to);
    const int startState = initMask * n + startCell;

    std::vector<int> stack;  // 显式栈
    stack.push_back(startState);
    visited[static_cast<size_t>(startState)] = 1;
    int foundState = -1;

    while (!stack.empty()) {
        const int st = stack.back();
        stack.pop_back();
        ++res.expanded;
        const int cell = st % n;
        const int mask = st / n;
        res.visitedOrder.push_back(m.posOf(cell));

        if (cell == targetCell) {
            foundState = st;
            break;
        }

        const std::vector<std::uint8_t>& sig = signalsOf(mask);
        const Pos p = m.posOf(cell);
        for (int d = 3; d >= 0; --d) {
            const int nr = p.r + kDr[d];
            const int nc = p.c + kDc[d];
            if (!m.inBounds(nr, nc)) continue;
            const Cell ck = m.at(nr, nc);
            if (ck == Cell::Wall) continue;
            const int nIdx = nr * m.cols() + nc;
            if (ck == Cell::Door && sig[static_cast<size_t>(nIdx)] == 0) continue;
            if (ck == Cell::Trap && sig[static_cast<size_t>(nIdx)] != 0 && !allowTraps) continue;

            int nextMask = mask;
            const int bit = c.switchBitAt(Pos{nr, nc});
            if (bit >= 0) nextMask ^= (1 << bit);

            const int nst = nextMask * n + nIdx;
            if (visited[static_cast<size_t>(nst)]) continue;
            visited[static_cast<size_t>(nst)] = 1;
            prev[static_cast<size_t>(nst)] = st;
            stack.push_back(nst);
        }
    }

    if (foundState >= 0) {
        std::vector<Pos> rev;
        for (int cur = foundState; cur != -1; cur = prev[static_cast<size_t>(cur)]) {
            rev.push_back(m.posOf(cur % n));
        }
        std::reverse(rev.begin(), rev.end());
        res.path = std::move(rev);
        res.found = !res.path.empty();
        res.trapsAllowed = allowTraps && res.found;
    }
    return res;
}

PathResult PathFinder::solveBfs(const GameLevel& level, Pos from, Pos to, int initialMask) {
    PathResult r = bfsPass(level, from, to, initialMask, /*allowTraps=*/false);
    if (r.found) return r;
    PathResult r2 = bfsPass(level, from, to, initialMask, /*allowTraps=*/true);
    if (r2.found) r2.trapsAllowed = true;
    return r2;
}

PathResult PathFinder::solveDfs(const GameLevel& level, Pos from, Pos to, int initialMask) {
    PathResult r = dfsPass(level, from, to, initialMask, /*allowTraps=*/false);
    if (r.found) return r;
    PathResult r2 = dfsPass(level, from, to, initialMask, /*allowTraps=*/true);
    if (r2.found) r2.trapsAllowed = true;
    return r2;
}

PathResult PathFinder::bfs(const Maze& maze, Pos from, Pos to) {
    return solveBfs(wrapMaze(maze), from, to, 0);
}

PathResult PathFinder::dfs(const Maze& maze, Pos from, Pos to) {
    return solveDfs(wrapMaze(maze), from, to, 0);
}

}  // namespace core
