#pragma once
// D 组 · 存档与记录：关卡树文件、通关进度、历史成绩（线性表 + CSV 持久化）

#include <cstddef>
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
// 去重追加；失败时 err 带回原因
bool markCompleted(const std::string& path, int levelId, std::string* err = nullptr);

// 安全写入进度：先写 progress.tmp 并校验读回，把旧存档备份成 progress.bak，
// 再用临时文件替换正式文件；任何一步失败都保留原进度不变
bool saveProgressSafe(const std::string& path, const std::vector<int>& completed, std::string* err = nullptr);

// 带备份恢复的读数：正式文件损坏/丢失时尝试 progress.bak，recovered=true 表示用了备份。
// 返回 false 表示正式存档损坏且没有可用备份（out 为空，可当全新进度继续）
bool loadProgressRecovered(const std::string& path, std::vector<int>& out, bool& recovered,
                           std::string& err);

struct GameRecord {
    std::string time;
    int levelId = -1;
    std::string levelName;
    std::string mode;    // single / battle_host / battle_guest
    std::string result;  // win / lose / quit
    int steps = 0;
    long long timeMs = 0;
    bool autoPath = false;  // 单人通关时是否用过「一键寻路」（不计入最佳纪录和排行榜）
};

// data/records.csv：文件不存在时返回 true 且 out 为空；损坏行会被跳过，不影响其余有效记录
bool loadRecords(const std::string& path, std::vector<GameRecord>& out);
bool appendRecord(const std::string& path, const GameRecord& rec, std::string* err = nullptr);

// 某关卡单人手动模式最佳成绩（按用时最短）
std::optional<GameRecord> bestSingle(const std::vector<GameRecord>& records, int levelId);

// 排行榜：筛出「单人 + 手动通关（未用自动寻路）」的成绩，按用时升序、用时相同按步数升序
// 排序（归并排序 O(n log n)），截取前 n 条。levelId >= 0 时只排该关卡
std::vector<GameRecord> topRecords(const std::vector<GameRecord>& records, std::size_t n = 10,
                                   int levelId = -1);

// 成绩统计（顺序表一次遍历）
struct RecordStats {
    int total = 0;       // 记录总条数
    int wins = 0;        // 单人手动通关次数（计入排行的次数）
    int autoWins = 0;    // 使用一键寻路通关的次数
    int battleWins = 0;  // 联机获胜次数
    long long bestMs = 0;  // 最短用时（wins==0 时无意义）
    long long avgMs = 0;   // 平均用时（整数毫秒）
};
RecordStats computeStats(const std::vector<GameRecord>& records, int levelId = -1);

}  // namespace persist
