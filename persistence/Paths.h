#pragma once
// D 组 · 运行目录与资源路径解析（地图、记录都相对 exe 所在目录）

#include <string>

namespace persist {

void setBaseDir(const std::string& dir);
const std::string& baseDir();
// 相对路径拼到 baseDir 下；已经是绝对路径则原样返回
std::string resolve(const std::string& relativeOrAbsolute);

}  // namespace persist
