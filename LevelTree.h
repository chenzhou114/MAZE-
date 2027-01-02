#pragma once
// A 组 · 关卡树：关卡按父子关系组织，通关后解锁子关卡（树的中序遍历/先序用栈实现）

#include <string>
#include <vector>

namespace core {

struct LevelNode {
    int id = -1;
    std::string name;
    std::string file;  // 地图文件相对路径，如 maps/01_beginner.maze
    int parent = -1;   // -1 表示根关卡
    std::vector<int> children;
    bool unlocked = false;
};

class LevelTree {
public:
    // 文本格式：每行 "id|名称|文件|父关卡id"，# 开头为注释
    static bool fromLines(const std::vector<std::string>& lines, LevelTree& out, std::string& err);
    std::vector<std::string> toLines() const;

    const std::vector<LevelNode>& nodes() const { return nodes_; }
    const LevelNode* find(int id) const;
    LevelNode* find(int id);
    const std::vector<int>& roots() const { return roots_; }
    int size() const { return static_cast<int>(nodes_.size()); }

    bool isUnlocked(int id) const;
    void unlockChildrenOf(int id);
    std::vector<int> childrenOf(int id) const;
    std::vector<int> parentChain(int id) const;
    std::vector<int> preorder() const;  // 先序遍历（显式栈，不用递归）

private:
    int indexOf(int id) const;

    std::vector<LevelNode> nodes_;
    std::vector<int> roots_;
};

}  // namespace core
