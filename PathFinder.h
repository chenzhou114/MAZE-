#pragma once
// A 组 · 寻路算法：BFS（队列，最短路）与 DFS（栈，任意可行路）
// 支持开关/门/陷阱/逻辑门：在「格子 + 开关组合」的状态图上搜索
//   · 门：当前信号为 0 时不可进入
//   · 陷阱：当前激活时优先绕开；绕不开时第二遍允许经过（只不过会眩晕）
//   · 开关：踩上去后开关组合翻转，后面的门/陷阱/逻辑门状态随之变化

#include <vector>

#include "core/Level.h"

namespace core {

struct PathResult {
    bool found = false;
    std::vector<Pos> path;          // 含起点与终点（同格会因开关状态不同重复出现）
    std::vector<Pos> visitedOrder;  // 访问顺序（供搜索过程对比/调试）
    int expanded = 0;               // 出队（BFS）或出栈（DFS）的状态数
    bool trapsAllowed = false;      // true = 第一遍绕开激活陷阱无解，第二遍允许经过陷阱
};

class PathFinder {
public:
    // 状态图 BFS 最短路：状态 = (格子, 开关组合)。initialMask 为开始时的开关状态
    static PathResult solveBfs(const GameLevel& level, Pos from, Pos to, int initialMask = 0);
    // 状态图 DFS：显式栈，返回任意可行路径
    static PathResult solveDfs(const GameLevel& level, Pos from, Pos to, int initialMask = 0);

    // 兼容旧接口：把无电路迷宫包装成空电路关卡
    static PathResult bfs(const Maze& maze, Pos from, Pos to);
    static PathResult dfs(const Maze& maze, Pos from, Pos to);

private:
    static PathResult bfsPass(const GameLevel& level, Pos from, Pos to, int initialMask, bool allowTraps);
    static PathResult dfsPass(const GameLevel& level, Pos from, Pos to, int initialMask, bool allowTraps);
};

}  // namespace core
