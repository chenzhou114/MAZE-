#pragma once
// D 组 · 存档与记录：关卡树文件、通关进度、历史成绩（线性表 + CSV 持久化）

#include <optional>
#include <string>
#include <vector>

#include "core/LevelTree.h"
#include "persistence/Paths.h"

namespace persist {

std::string nowString();  // "2026-12-17 22:45:01"

bool readLines(const std::string& path, std::vector<std::string>& out, std::string& err);
bool writeLines(const std::string& path, const std::vector<std::string>& lines, std::string& err);

// 读取 data/levels.txt 构建关卡树
bool loadLevelTree(const std::string& path, core::LevelTree& tree, std::string& err);

// data/progress.txt：每行一个已通关关卡 id
std::vector<int> loadProgress(const std::string& path);
bool saveProgress(const std::string& path, const std::vector<int>& completed);
bool markCompleted(const std::string& path, int levelId);  // 去重追加

struct GameRecord {
    std::string time;
    int levelId = -1;
    std::string levelName;
    std::string mode;    // single / battle_host / battle_guest
    std::string result;  // win / lose / quit
    int steps = 0;
    long long timeMs = 0;
};

// data/records.csv：文件不存在时返回 true 且 out 为空
bool loadRecords(const std::string& path, std::vector<GameRecord>& out);
bool appendRecord(const std::string& path, const GameRecord& rec, std::string* err = nullptr);

// 某关卡单人模式最佳成绩（按用时最短）
std::optional<GameRecord> bestSingle(const std::vector<GameRecord>& records, int levelId);

}  // namespace persist
