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

bool markCompleted(const std::string& path, int levelId) {
    std::vector<int> done = loadProgress(path);
    if (std::find(done.begin(), done.end(), levelId) != done.end()) return true;
    done.push_back(levelId);
    return saveProgress(path, done);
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
        if (f.size() < 7) continue;
        GameRecord r;
        r.time = f[0];
        try {
            r.levelId = std::stoi(f[1]);
            r.steps = std::stoi(f[5]);
            r.timeMs = std::stoll(f[6]);
        } catch (...) {
            continue;
        }
        r.levelName = f[2];
        r.mode = f[3];
        r.result = f[4];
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
        if (needsHeader) of << "time,levelId,levelName,mode,result,steps,timeMs\n";
        of << cleanField(rec.time) << ',' << rec.levelId << ',' << cleanField(rec.levelName) << ','
           << cleanField(rec.mode) << ',' << cleanField(rec.result) << ',' << rec.steps << ','
           << rec.timeMs << '\n';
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
        if (r.levelId != levelId || r.mode != "single" || r.result != "win") continue;
        if (!best || r.timeMs < best->timeMs) best = r;
    }
    return best;
}

}  // namespace persist
