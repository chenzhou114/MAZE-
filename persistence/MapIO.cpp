#include "persistence/MapIO.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace persist {

bool parseLevelText(const std::string& text, core::GameLevel& out, std::string& err) {
    // 去掉记事本保存的 UTF-8 BOM，避免第一行（文件头/首行网格）识别失败
    size_t start = 0;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        start = 3;
    }
    std::vector<std::string> lines;
    std::string cur;
    std::istringstream in(text.substr(start));
    while (std::getline(in, cur)) lines.push_back(cur);
    if (!core::GameLevel::fromLines(lines, out, err)) return false;
    return true;
}

std::string levelToText(const core::GameLevel& level) {
    std::ostringstream out;
    for (const std::string& l : level.toLines()) out << l << "\n";
    return out.str();
}

bool loadLevelFile(const std::string& path, core::GameLevel& out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        err = "无法打开关卡文件: " + path;
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string perr;
    if (!parseLevelText(ss.str(), out, perr)) {
        err = perr + "（" + path + "）";
        return false;
    }
    return true;
}

bool saveLevelFile(const std::string& path, const core::GameLevel& level, std::string& err) {
    std::error_code ec;
    const std::filesystem::path fp(path);
    if (fp.has_parent_path()) std::filesystem::create_directories(fp.parent_path(), ec);
    std::ofstream of(path, std::ios::binary | std::ios::trunc);
    if (!of) {
        err = "无法写入关卡文件: " + path;
        return false;
    }
    of << levelToText(level);
    if (!of.good()) {
        err = "写入关卡文件失败: " + path;
        return false;
    }
    return true;
}

}  // namespace persist
