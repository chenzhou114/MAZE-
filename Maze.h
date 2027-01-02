#pragma once
// A 组 · 迷宫图模型：把迷宫看成隐式网格图（格子 = 顶点，四邻接 = 边）

#include <string>
#include <vector>

#include "core/Types.h"

namespace core {

class Maze {
public:
    Maze() = default;
    Maze(int rows, int cols, Cell fill = Cell::Path);

    // 用字符行构造（每行只允许 # . S E T，行等长）
    static bool fromLines(const std::vector<std::string>& lines, Maze& out, std::string& err);
    std::vector<std::string> toLines() const;

    // 校验：行等长、至少 1 格、恰好一个起点 S、恰好一个终点 E
    bool validate(std::string& err) const;

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    bool inBounds(int r, int c) const { return r >= 0 && c >= 0 && r < rows_ && c < cols_; }
    bool inBounds(Pos p) const { return inBounds(p.r, p.c); }

    Cell at(int r, int c) const { return cells_[static_cast<size_t>(r) * cols_ + c]; }
    Cell at(Pos p) const { return at(p.r, p.c); }
    void set(int r, int c, Cell v) { cells_[static_cast<size_t>(r) * cols_ + c] = v; }
    void set(Pos p, Cell v) { set(p.r, p.c, v); }

    // 不是墙且在界内
    bool isPassable(int r, int c) const {
        return inBounds(r, c) && at(r, c) != Cell::Wall;
    }

    // 图邻接：上下左右中可通行的格子（BFS/DFS 都从这里扩展）
    std::vector<Pos> neighbors(Pos p) const;

    Pos start() const;
    Pos goal() const;
    bool hasStart() const { return start().r >= 0; }
    bool hasGoal() const { return goal().r >= 0; }

    int indexOf(Pos p) const { return p.r * cols_ + p.c; }
    Pos posOf(int index) const { return Pos{index / cols_, index % cols_}; }

    const std::string& name() const { return name_; }
    void setName(const std::string& n) { name_ = n; }

private:
    int rows_ = 0;
    int cols_ = 0;
    std::vector<Cell> cells_;
    std::string name_;
};

}  // namespace core
