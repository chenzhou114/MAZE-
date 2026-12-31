#include "persistence/Paths.h"

#include <filesystem>

namespace persist {

namespace {
std::string g_baseDir = ".";
}

void setBaseDir(const std::string& dir) {
    std::error_code ec;
    // 不在这里转绝对路径：程序启动时会把工作目录切到 exe 所在目录，base 传 "." 即可，
    // 这样文件访问全部使用 ASCII 相对路径，避免 MinGW 在中文绝对路径下的编码问题。
    const std::filesystem::path p = std::filesystem::path(dir).lexically_normal();
    g_baseDir = (p.string().empty()) ? "." : p.string();
    (void)ec;
}

const std::string& baseDir() { return g_baseDir; }

std::string resolve(const std::string& relativeOrAbsolute) {
    std::filesystem::path p(relativeOrAbsolute);
    if (p.is_absolute()) return p.lexically_normal().string();
    return (std::filesystem::path(g_baseDir) / p).lexically_normal().string();
}

}  // namespace persist
