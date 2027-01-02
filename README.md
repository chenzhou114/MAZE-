# 迷宫闯关对战系统 · 成员 D 阶段成果

C++17 + Qt 6 Widgets，数据结构课程设计，四人分组协作。

## 阶段进度

| 阶段 | 内容 | 状态 |
|---|---|---|
| 一 | 需求分析与接口设计 | 已完成 |
| 二 | 核心实现 | 已完成 |
| 三 | 模块改进（排行榜 / 异常处理 / 存档备份） | 已完成 |
| 集成与交付 | 等 A/B/C 模块提交后汇总 | 待开始 |

## 本阶段交付（persistence 模块）

- `persistence/Paths.cpp`：资源相对路径解析
- `persistence/MapIO.cpp`：`.maze` 关卡文件读写（兼容 MAZE 1 / MAZE 2）；解析时去除 UTF-8 BOM
- `persistence/Records.cpp`：
  - 关卡树、`progress.txt`、`records.csv` 读写，写记录带重试
  - `topRecords`：归并排序 O(n log n)，按用时升序（用时相同按步数）取前 10 名；`computeStats` 统计
  - `GameRecord::autoPath`（CSV 第 8 列，兼容旧 7 列数据）：自动寻路通关不计入最佳纪录与排行
  - `saveProgressSafe` / `loadProgressRecovered`：写临时文件 → 校验 → 备份 `.bak` → 替换，损坏时自动恢复
  - `appendRecord` / `markCompleted` 失败时可通过 `err` 取回原因

D 组模块已完成。集成与可执行交付等 A/B/C 三个模块交齐后再做。

## 附：完整项目说明

见 `课程设计详细解析.md`；运行方式与交付物清单在集成阶段补齐。

## 分组与分支

| 分支 | 成员 | 模块 |
|---|---|---|
| dev1 | 成员 A | core：数据结构与算法 |
| dev2 | 成员 B | client：Qt 界面 |
| dev3 | 成员 C | net：局域网 P2P |
| dev4 | 成员 D（本分支） | persistence：文件读写 / 存档 / 历史记录 |

`main` 为汇总版本，各分支改完发 Pull Request 合并。
