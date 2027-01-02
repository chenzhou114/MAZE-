#pragma once
// A 组 · 关卡 = 迷宫网格 + 红石电路；负责 MAZE 2 文本格式的解析与序列化
//
// MAZE 2 文本示例：
//   MAZE 2
//   name=开关与门
//   grid
//   #########
//   #S..K..D#
//   #########
//   links
//   wire 1,4 -> 1,7
// 坐标 (行,列) 从 0 开始；MAZE 1 旧格式仍然兼容（无 links 段，按空电路处理）。

#include <string>
#include <vector>

#include "core/Circuit.h"
#include "core/Maze.h"

namespace core {

struct GameLevel {
    Maze maze;
    Circuit circuit;

    std::vector<std::string> toLines() const;
    static bool fromLines(const std::vector<std::string>& rawLines, GameLevel& out, std::string& err);
};

}  // namespace core
