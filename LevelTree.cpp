#include "core/LevelTree.h"

#include <algorithm>
#include <sstream>

namespace core {

namespace {

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        const size_t pos = s.find(sep, start);
        if (pos == std::string::npos) {
            out.push_back(s.substr(start));
            break;
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    return out;
}

bool parseInt(const std::string& s, int& out) {
    try {
        size_t used = 0;
        const int v = std::stoi(s, &used);
        if (used != s.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace

int LevelTree::indexOf(int id) const {
    for (size_t i = 0; i < nodes_.size(); ++i)
        if (nodes_[i].id == id) return static_cast<int>(i);
    return -1;
}

bool LevelTree::fromLines(const std::vector<std::string>& lines, LevelTree& out, std::string& err) {
    LevelTree tree;
    for (size_t lineNo = 0; lineNo < lines.size(); ++lineNo) {
        const std::string line = trim(lines[lineNo]);
        if (line.empty() || line[0] == '#') continue;
        const std::vector<std::string> parts = split(line, '|');
        if (parts.size() != 4) {
            err = "levels.txt 第 " + std::to_string(lineNo + 1) + " 行字段数不是 4";
            return false;
        }
        LevelNode n;
        if (!parseInt(trim(parts[0]), n.id) || n.id < 0) {
            err = "levels.txt 第 " + std::to_string(lineNo + 1) + " 行关卡 id 非法";
            return false;
        }
        n.name = trim(parts[1]);
        n.file = trim(parts[2]);
        if (!parseInt(trim(parts[3]), n.parent)) {
            err = "levels.txt 第 " + std::to_string(lineNo + 1) + " 行父关卡 id 非法";
            return false;
        }
        if (n.name.empty() || n.file.empty()) {
            err = "levels.txt 第 " + std::to_string(lineNo + 1) + " 行名称或文件为空";
            return false;
        }
        if (tree.indexOf(n.id) >= 0) {
            err = "levels.txt 第 " + std::to_string(lineNo + 1) + " 行关卡 id 重复: " + std::to_string(n.id);
            return false;
        }
        tree.nodes_.push_back(n);
    }
    if (tree.nodes_.empty()) {
        err = "关卡树为空";
        return false;
    }
    // 第二遍：挂父子关系并检查合法性
    for (LevelNode& n : tree.nodes_) {
        if (n.parent == -1) {
            tree.roots_.push_back(n.id);
            continue;
        }
        const int pi = tree.indexOf(n.parent);
        if (pi < 0) {
            err = "关卡 " + std::to_string(n.id) + " 的父关卡 " + std::to_string(n.parent) + " 不存在";
            return false;
        }
        tree.nodes_[static_cast<size_t>(pi)].children.push_back(n.id);
    }
    // 检查环路：沿父链向上，步数不能超过节点数
    for (const LevelNode& n : tree.nodes_) {
        int cur = n.parent;
        int guard = 0;
        while (cur != -1) {
            if (cur == n.id || ++guard > tree.size()) {
                err = "关卡树存在环路（关卡 " + std::to_string(n.id) + "）";
                return false;
            }
            const LevelNode* p = tree.find(cur);
            cur = p ? p->parent : -1;
        }
    }
    for (int rid : tree.roots_) {
        const int idx = tree.indexOf(rid);
        if (idx >= 0) tree.nodes_[static_cast<size_t>(idx)].unlocked = true;
    }
    out = std::move(tree);
    return true;
}

std::vector<std::string> LevelTree::toLines() const {
    std::vector<std::string> out;
    out.push_back("# id|名称|地图文件|父关卡id（-1 表示根关卡）");
    for (const LevelNode& n : nodes_) {
        std::ostringstream oss;
        oss << n.id << "|" << n.name << "|" << n.file << "|" << n.parent;
        out.push_back(oss.str());
    }
    return out;
}

const LevelNode* LevelTree::find(int id) const {
    const int idx = indexOf(id);
    return idx < 0 ? nullptr : &nodes_[static_cast<size_t>(idx)];
}

LevelNode* LevelTree::find(int id) {
    const int idx = indexOf(id);
    return idx < 0 ? nullptr : &nodes_[static_cast<size_t>(idx)];
}

bool LevelTree::isUnlocked(int id) const {
    const LevelNode* n = find(id);
    return n && n->unlocked;
}

void LevelTree::unlockChildrenOf(int id) {
    const LevelNode* n = find(id);
    if (!n) return;
    for (int cid : n->children) {
        LevelNode* c = find(cid);
        if (c) c->unlocked = true;
    }
}

std::vector<int> LevelTree::childrenOf(int id) const {
    const LevelNode* n = find(id);
    return n ? n->children : std::vector<int>{};
}

std::vector<int> LevelTree::parentChain(int id) const {
    std::vector<int> chain;
    int cur = id;
    int guard = 0;
    while (cur != -1 && ++guard <= size() + 1) {
        chain.push_back(cur);
        const LevelNode* n = find(cur);
        cur = n ? n->parent : -1;
    }
    std::reverse(chain.begin(), chain.end());  // 根 -> 自己
    return chain;
}

std::vector<int> LevelTree::preorder() const {
    std::vector<int> out;
    std::vector<int> st;  // 显式栈
    for (auto it = roots_.rbegin(); it != roots_.rend(); ++it) st.push_back(*it);
    while (!st.empty()) {
        const int id = st.back();
        st.pop_back();
        out.push_back(id);
        const LevelNode* n = find(id);
        if (!n) continue;
        for (auto it = n->children.rbegin(); it != n->children.rend(); ++it) st.push_back(*it);
    }
    return out;
}

}  // namespace core
