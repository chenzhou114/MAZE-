#pragma once
// A 组 · 随机迷宫生成（DFS 回溯挖通道），并加入开关 / 门 / 逻辑门 / 动态陷阱
// 每次生成都会用状态图 BFS 验证「从起点到终点确实有解」，不通就换一套布局重试；
// 即使多次重试失败也有保底方案（去掉门、只保留不阻碍通行的机关），保证不会出现死局。

#include <cstdint>
#include <string>

#include "core/Level.h"

namespace core {

class MapGenerator {
public:
    // rows/cols 会向上取奇数（最小 7）。trapCount 为陷阱格数量（尽量精确放置）。
    // 返回的关卡一定存在从起点到终点的可行路线；seed 相同则结果相同（含机关布局）。
    static GameLevel generate(int rows, int cols, int trapCount, std::uint32_t seed,
                              std::string* err = nullptr);
};

}  // namespace core
