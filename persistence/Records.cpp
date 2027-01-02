#include "persistence/Records.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>
#include <chrono>

namespace persist {

namespace {

std::string cleanField(const std::string& s) {
    std::string out = s;
    for (char& ch : out) {
        if (ch == ',' || ch == '\n' || ch == '\r' || ch == '|' || ch == ';') ch = ' ';
    }
    return out;
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    size_t start = 0;
    for (size_t i = 0; i <= line.size(); ++i) {
        if (i == line.size() || line[i] == ',') {
            out.push_back(line.substr(start, i - start));
            start = i + 1;
        }
    }
    return out;
}

bool ensureParentDir(const std::string& path) {
    std::error_code ec;
    const std::filesystem::path fp(path);
    if (fp.has_parent_path()) std::filesystem::create_directories(fp.parent_path(), ec);
    return true;
}

std::string trimSpace(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

// 进度文件逐行解析：空行跳过，每行必须是一个完整整数，遇到非法行即判定文件损坏
bool parseProgressFile(const std::string& path, std::vector<int>& out) {
    out.clear();
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        const std::string t = trimSpace(line);
        if (t.empty()) continue;
        try {
            size_t used = 0;
            const int id = std::stoi(t, &used);
            if (used != t.size()) return false;
            out.push_back(id);
        } catch (...) {
            return false;
        }
    }
    return true;
}

void dedupIds(std::vector<int>& ids) {
    std::vector<int> unique;
    for (int id : ids) {
        if (std::find(unique.begin(), unique.end(), id) == unique.end()) unique.push_back(id);
    }
    ids.swap(unique);
}

// 排行比较：用时短在前；用时相同，步数少在前
bool rankBefore(const GameRecord& a, const GameRecord& b) {
    if (a.timeMs != b.timeMs) return a.timeMs < b.timeMs;
    return a.steps < b.steps;
}

// 归并排序（分治 + 合并，O(n log n)，稳定）
void mergeRange(std::vector<GameRecord>& a, std::vector<GameRecord>& tmp, size_t lo, size_t hi) {
    if (hi - lo <= 1) return;
    const size_t mid = lo + (hi - lo) / 2;
    mergeRange(a, tmp, lo, mid);
    mergeRange(a, tmp, mid, hi);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (rankBefore(a[j], a[i])) tmp[k++] = a[j++];
        else tmp[k++] = a[i++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (size_t t = lo; t < hi; ++t) a[t] = tmp[t];
}

void mergeSortRecords(std::vector<GameRecord>& a) {
    if (a.size() < 2) return;
    std::vector<GameRecord> tmp(a.size());
    mergeRange(a, tmp, 0, a.size());
}

}  // namespace

std::string nowString() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

bool readLines(const std::string& path, std::vector<std::string>& out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        err = "无法打开文件: " + path;
        return false;
    }
    out.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
    }
    return true;
}

bool writeLines(const std::string& path, const std::vector<std::string>& lines, std::string& err) {
    ensureParentDir(path);
    std::ofstream of(path, std::ios::binary | std::ios::trunc);
    if (!of) {
        err = "无法写入文件: " + path;
        return false;
    }
    for (const std::string& l : lines) of << l << "\n";
    if (!of.good()) {
        err = "写入文件失败: " + path;
        return false;
    }
    return true;
}

bool loadLevelTree(const std::string& path, core::LevelTree& tree, std::string& err) {
    std::vector<std::string> lines;
    if (!readLines(path, lines, err)) return false;
    return core::LevelTree::fromLines(lines, tree, err);
}

std::vector<int> loadProgress(const std::string& path) {
    std::vector<int> done;
    std::ifstream in(path);
    if (!in) return done;
    int id = 0;
    while (in >> id) {
        if (std::find(done.begin(), done.end(), id) == done.end()) done.push_back(id);
    }
    return done;
}

bool saveProgress(const std::string& path, const std::vector<int>& completed) {
    ensureParentDir(path);
    std::ofstream of(path, std::ios::trunc);
    if (!of) return false;
    for (int id : completed) of << id << "\n";
    return of.good();
}

bool saveProgressSafe(const std::string& path, const std::vector<int>& completed, std::string* err) {
    ensureParentDir(path);
    const std::string tmpPath = path + ".tmp";
    const std::string bakPath = path + ".bak";

    // 1) 先写临时文件
    {
        std::ofstream of(tmpPath, std::ios::trunc);
        if (!of) {
            if (err) *err = "无法写入临时进度文件: " + tmpPath;
            return false;
        }
        for (int id : completed) of << id << "\n";
        of.flush();
        if (!of.good()) {
            if (err) *err = "写入临时进度文件失败: " + tmpPath;
            std::error_code ec2;
            std::filesystem::remove(tmpPath, ec2);
            return false;
        }
    }

    // 2) 校验临时文件能完整读回
    std::vector<int> check;
    if (!parseProgressFile(tmpPath, check) || check.size() != completed.size()) {
        if (err) *err = "临时进度文件校验失败";
        std::error_code ec2;
        std::filesystem::remove(tmpPath, ec2);
        return false;
    }

    // 3) 把上一版正式存档备份成 .bak
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        std::filesystem::copy_file(path, bakPath, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            if (err) *err = "无法备份旧进度: " + ec.message();
            std::error_code ec2;
            std::filesystem::remove(tmpPath, ec2);
            return false;
        }
    }

    // 4) 用临时文件替换正式文件
    std::filesystem::rename(tmpPath, path, ec);
    if (ec) {
        // Windows 上目标已存在时 rename 可能失败：先删旧文件再改名
        std::error_code ec2;
        std::filesystem::remove(path, ec2);
        std::filesystem::rename(tmpPath, path, ec);
        if (ec) {
            if (err) *err = "替换进度文件失败: " + ec.message();
            std::error_code ec3;
            std::filesystem::remove(tmpPath, ec3);
            return false;
        }
    }
    return true;
}

bool loadProgressRecovered(const std::string& path, std::vector<int>& out, bool& recovered,
                           std::string& err) {
    recovered = false;
    out.clear();
    std::error_code ec;
    const bool exists = std::filesystem::exists(path, ec);

    if (exists) {
        if (parseProgressFile(path, out)) {
            dedupIds(out);
            return true;
        }
        // 正式存档损坏：尝试备份
        std::vector<int> bak;
        if (parseProgressFile(path + ".bak", bak)) {
            out.swap(bak);
            dedupIds(out);
            recovered = true;
            err = "进度文件损坏，已从备份 progress.bak 恢复";
            return true;
        }
        err = "进度文件损坏且没有可用备份，将按全新进度开始";
        return false;
    }

    // 正式文件不存在：可能被误删，看看有没有备份可捡
    std::vector<int> bak;
    if (parseProgressFile(path + ".bak", bak) && !bak.empty()) {
        out.swap(bak);
        dedupIds(out);
        recovered = true;
        err = "未找到进度文件，已从备份 progress.bak 恢复";
        return true;
    }
    err = "尚未有进度文件，按全新进度开始";
    return true;
}

bool markCompleted(const std::string& path, int levelId, std::string* err) {
    std::vector<int> done = loadProgress(path);
    if (std::find(done.begin(), done.end(), levelId) != done.end()) return true;
    done.push_back(levelId);
    return saveProgressSafe(path, done, err);
}

bool loadRecords(const std::string& path, std::vector<GameRecord>& out) {
    out.clear();
    std::ifstream in(path, std::ios::binary);
    if (!in) return true;  // 还没有记录文件很正常
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (first) {
            first = false;
            if (line.rfind("time,", 0) == 0) continue;  // 表头
        }
        const std::vector<std::string> f = splitCsv(line);
        if (f.size() < 7) continue;  // 残缺行直接跳过
        GameRecord r;
        r.time = f[0];
        try {
            size_t used = 0;
            r.levelId = std::stoi(f[1], &used);
            if (used != f[1].size()) continue;
            r.steps = std::stoi(f[5], &used);
            if (used != f[5].size()) continue;
            r.timeMs = std::stoll(f[6], &used);
            if (used != f[6].size()) continue;
        } catch (...) {
            continue;
        }
        r.levelName = f[2];
        r.mode = f[3];
        r.result = f[4];
        r.autoPath = (f.size() >= 8 && f[7] == "1");
        out.push_back(std::move(r));
    }
    return true;
}

bool appendRecord(const std::string& path, const GameRecord& rec, std::string* err) {
    ensureParentDir(path);
    // 两个客户端可能几乎同时结算，短暂重试避免 Windows 文件共享冲突丢记录
    for (int attempt = 0; attempt < 6; ++attempt) {
        std::error_code ec;
        const bool needsHeader = !std::filesystem::exists(path, ec) || std::filesystem::file_size(path, ec) == 0;
        std::ofstream of(path, std::ios::binary | std::ios::app);
        if (!of) {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            continue;
        }
        if (needsHeader) of << "time,levelId,levelName,mode,result,steps,timeMs,auto\n";
        of << cleanField(rec.time) << ',' << rec.levelId << ',' << cleanField(rec.levelName) << ','
           << cleanField(rec.mode) << ',' << cleanField(rec.result) << ',' << rec.steps << ','
           << rec.timeMs << ',' << (rec.autoPath ? 1 : 0) << '\n';
        of.flush();
        if (of.good()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }
    if (err) *err = "写入记录失败（可能文件被占用）: " + path;
    return false;
}

std::optional<GameRecord> bestSingle(const std::vector<GameRecord>& records, int levelId) {
    std::optional<GameRecord> best;
    for (const GameRecord& r : records) {
        if (r.levelId != levelId || r.mode != "single" || r.result != "win" || r.autoPath) continue;
        if (!best || r.timeMs < best->timeMs) best = r;
    }
    return best;
}

std::vector<GameRecord> topRecords(const std::vector<GameRecord>& records, std::size_t n, int levelId) {
    std::vector<GameRecord> picked;
    for (const GameRecord& r : records) {
        if (r.mode != "single" || r.result != "win" || r.autoPath) continue;
        if (levelId >= 0 && r.levelId != levelId) continue;
        picked.push_back(r);
    }
    mergeSortRecords(picked);
    if (picked.size() > n) picked.resize(n);
    return picked;
}

RecordStats computeStats(const std::vector<GameRecord>& records, int levelId) {
    RecordStats s;
    long long sumMs = 0;
    for (const GameRecord& r : records) {
        if (levelId >= 0 && r.levelId != levelId) continue;
        ++s.total;
        if (r.mode == "single" && r.result == "win") {
            if (r.autoPath) {
                ++s.autoWins;
            } else {
                ++s.wins;
                sumMs += r.timeMs;
                if (s.bestMs == 0 || r.timeMs < s.bestMs) s.bestMs = r.timeMs;
            }
        } else if (r.result == "win" && (r.mode == "battle_host" || r.mode == "battle_guest")) {
            ++s.battleWins;
        }
    }
    if (s.wins > 0) s.avgMs = sumMs / s.wins;
    return s;
}

}  // namespace persist
