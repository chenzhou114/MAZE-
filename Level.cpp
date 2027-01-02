#include "core/Level.h"

#include <sstream>

namespace core {

namespace {

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

bool parseCoord(const std::string& s, Pos& out) {
    const size_t comma = s.find(',');
    if (comma == std::string::npos) return false;
    try {
        size_t used = 0;
        const std::string a = s.substr(0, comma);
        const std::string b = s.substr(comma + 1);
        const int r = std::stoi(a, &used);
        if (used != a.size()) return false;
        const int c = std::stoi(b, &used);
        if (used != b.size()) return false;
        if (r < 0 || c < 0) return false;
        out = Pos{r, c};
        return true;
    } catch (...) {
        return false;
    }
}

bool parseWireLine(const std::string& line, Pos& from, Pos& to) {
    std::istringstream iss(line);
    std::vector<std::string> tok;
    std::string t;
    while (iss >> t) tok.push_back(t);
    if (tok.size() != 4 || tok[0] != "wire" || tok[2] != "->") return false;
    return parseCoord(tok[1], from) && parseCoord(tok[3], to);
}

}  // namespace

bool GameLevel::fromLines(const std::vector<std::string>& rawLines, GameLevel& out, std::string& err) {
    // 去掉行尾 \r
    std::vector<std::string> lines;
    lines.reserve(rawLines.size());
    for (const std::string& l : rawLines) {
        if (!l.empty() && l.back() == '\r') lines.push_back(l.substr(0, l.size() - 1));
        else lines.push_back(l);
    }

    size_t i = 0;
    while (i < lines.size() && trim(lines[i]).empty()) ++i;
    if (i >= lines.size()) {
        err = "关卡文件为空";
        return false;
    }
    const std::string header = trim(lines[i]);
    int version = 0;
    if (header == "MAZE 1") version = 1;
    else if (header == "MAZE 2") version = 2;
    else {
        err = "关卡文件头必须是 MAZE 1 或 MAZE 2";
        return false;
    }
    ++i;

    std::string name;
    bool sawGrid = false;
    while (i < lines.size() && !sawGrid) {
        const std::string t = trim(lines[i]);
        if (t.empty()) {
            ++i;
            continue;
        }
        if (t == "grid") {
            sawGrid = true;
            ++i;
            break;
        }
        if (t.rfind("name=", 0) == 0) {
            name = trim(t.substr(5));
            ++i;
            continue;
        }
        err = "关卡文件头存在无法识别的行: " + t;
        return false;
    }
    if (!sawGrid) {
        err = "关卡文件缺少 grid 段";
        return false;
    }

    std::vector<std::string> grid;
    std::vector<std::pair<Pos, Pos>> wireCoords;
    bool sawLinks = false;
    for (; i < lines.size(); ++i) {
        const std::string raw = lines[i];
        const std::string t = trim(raw);
        if (!sawLinks && version == 2 && t == "links") {
            sawLinks = true;
            continue;
        }
        if (!sawLinks) {
            if (t.empty()) continue;  // 网格行不会为空
            grid.push_back(raw);
        } else {
            if (t.empty() || (!t.empty() && t[0] == '#')) continue;
            Pos a, b;
            if (!parseWireLine(t, a, b)) {
                err = "links 段格式错误（应为: wire 行,列 -> 行,列）: " + t;
                return false;
            }
            wireCoords.emplace_back(a, b);
        }
    }

    GameLevel lv;
    if (!Maze::fromLines(grid, lv.maze, err)) return false;
    if (!name.empty()) lv.maze.setName(name);

    std::string werr;
    for (const auto& w : wireCoords) {
        if (!lv.circuit.addWire(w.first, w.second, werr)) {
            err = werr;
            return false;
        }
    }
    if (!lv.circuit.validate(lv.maze, werr)) {
        err = werr;
        return false;
    }
    out = std::move(lv);
    return true;
}

std::vector<std::string> GameLevel::toLines() const {
    std::vector<std::string> out;
    out.push_back("MAZE 2");
    out.push_back("name=" + (maze.name().empty() ? std::string("未命名关卡") : maze.name()));
    out.push_back("grid");
    for (const std::string& l : maze.toLines()) out.push_back(l);
    out.push_back("links");
    for (const Wire& w : circuit.wires()) {
        out.push_back("wire " + std::to_string(w.from.r) + "," + std::to_string(w.from.c) + " -> " +
                      std::to_string(w.to.r) + "," + std::to_string(w.to.c));
    }
    return out;
}

}  // namespace core
