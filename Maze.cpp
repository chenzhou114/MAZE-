#include "core/Maze.h"

namespace core {

Maze::Maze(int rows, int cols, Cell fill)
    : rows_(rows), cols_(cols), cells_(static_cast<size_t>(rows) * cols, fill) {}

bool Maze::fromLines(const std::vector<std::string>& lines, Maze& out, std::string& err) {
    if (lines.empty()) {
        err = "地图为空";
        return false;
    }
    const size_t width = lines.front().size();
    if (width == 0) {
        err = "地图宽度为 0";
        return false;
    }
    Maze m(static_cast<int>(lines.size()), static_cast<int>(width), Cell::Path);
    for (int r = 0; r < m.rows_; ++r) {
        const std::string& line = lines[static_cast<size_t>(r)];
        if (line.size() != width) {
            err = "第 " + std::to_string(r + 1) + " 行长度不一致";
            return false;
        }
        for (int c = 0; c < m.cols_; ++c) {
            Cell cell;
            if (!parseCellChar(line[static_cast<size_t>(c)], cell)) {
                err = "非法字符 '" + std::string(1, line[static_cast<size_t>(c)]) +
                      "'（第 " + std::to_string(r + 1) + " 行第 " + std::to_string(c + 1) + " 列）";
                return false;
            }
            m.set(r, c, cell);
        }
    }
    if (!m.validate(err)) return false;
    out = m;
    return true;
}

std::vector<std::string> Maze::toLines() const {
    std::vector<std::string> lines;
    lines.reserve(static_cast<size_t>(rows_));
    for (int r = 0; r < rows_; ++r) {
        std::string line;
        line.reserve(static_cast<size_t>(cols_));
        for (int c = 0; c < cols_; ++c) line.push_back(cellChar(at(r, c)));
        lines.push_back(std::move(line));
    }
    return lines;
}

bool Maze::validate(std::string& err) const {
    if (rows_ <= 0 || cols_ <= 0 || cells_.size() != static_cast<size_t>(rows_) * cols_) {
        err = "地图尺寸非法";
        return false;
    }
    int starts = 0, goals = 0;
    for (Cell c : cells_) {
        if (c == Cell::Start) ++starts;
        else if (c == Cell::End) ++goals;
    }
    if (starts != 1) {
        err = "起点 S 的数量必须为 1（当前 " + std::to_string(starts) + " 个）";
        return false;
    }
    if (goals != 1) {
        err = "终点 E 的数量必须为 1（当前 " + std::to_string(goals) + " 个）";
        return false;
    }
    return true;
}

std::vector<Pos> Maze::neighbors(Pos p) const {
    std::vector<Pos> out;
    out.reserve(4);
    for (int d = 0; d < 4; ++d) {
        const int nr = p.r + kDr[d];
        const int nc = p.c + kDc[d];
        if (isPassable(nr, nc)) out.push_back(Pos{nr, nc});
    }
    return out;
}

Pos Maze::start() const {
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            if (at(r, c) == Cell::Start) return Pos{r, c};
    return Pos{-1, -1};
}

Pos Maze::goal() const {
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            if (at(r, c) == Cell::End) return Pos{r, c};
    return Pos{-1, -1};
}

}  // namespace core
