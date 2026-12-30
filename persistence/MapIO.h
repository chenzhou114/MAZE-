#pragma once
// D 组 · 关卡文件读写：.maze 纯文本（MAZE 2：网格 + 红石连线；兼容 MAZE 1）

#include <string>

#include "core/Level.h"

namespace persist {

bool parseLevelText(const std::string& text, core::GameLevel& out, std::string& err);
std::string levelToText(const core::GameLevel& level);

bool loadLevelFile(const std::string& path, core::GameLevel& out, std::string& err);
bool saveLevelFile(const std::string& path, const core::GameLevel& level, std::string& err);

}  // namespace persist
