# 迷宫闯关对战系统 · 成员 B 阶段成果

C++17 + Qt 6 Widgets，数据结构课程设计，四人分组协作。

## 阶段进度

| 阶段 | 内容 | 状态 |
|---|---|---|
| 一 | 需求分析与界面接口设计 | 已完成 |
| 二 | 核心实现（Qt 界面与主控） | 已完成 |
| 三 | 模块改进（记录页 / 随机抽关 / 异常与掉线处理） | 已完成 |
| 集成与交付 | 等 A/C/D 模块提交后汇总 | 待开始 |

## 本阶段交付（client 模块）

- `client/main.cpp`、`client/Theme.h`：程序入口、Fusion 浅色主题与 QSS、`formatMs`
- `client/MazeView.h/.cpp`：自绘迷宫控件（格子 / 红石连线 / 信号 / 路径 / 陷阱 / 棋子），只向外发 `moveRequested` 方向信号
- `client/MenuPage.h/.cpp`：主菜单
- `client/LevelSelectPage.h/.cpp`：关卡树勾选、地图预览、随机抽关、随机生成
- `client/SinglePage.h/.cpp`：单人闯关，手动 / 一键寻路逐格自动走，通关写记录
- `client/LobbyPage.h/.cpp`：联机大厅（房主等待 + UDP 广播、加入方扫描房间 + 手动 IP）
- `client/BattlePage.h/.cpp`：左右双棋盘对战，房主权威状态机 + 加入方镜像
- `client/RecordsPage.h/.cpp`：历史记录表（倒序、模式/结果中文化、胜负着色）
- `client/MainWindow.h/.cpp`：页面切换、关卡树与进度、网络消息轮询（10 ms）与分发

> 依赖的 `core/`（dev1）、`net/`（dev3）、`persistence/`（dev4）由其他成员在各自分支提供，
> 接口以《课程设计详细解析》为准；集成前 client 模块单独不编译，集成阶段统一构建。

## 附：完整项目说明

见 `课程设计详细解析.md`；运行方式与交付物清单在集成阶段补齐。

## 分组与分支

| 分支 | 成员 | 模块 |
|---|---|---|
| dev1 | 成员 A | core：数据结构与算法 |
| dev2 | 成员 B（本分支） | client：Qt 界面与主控 |
| dev3 | 成员 C | net：局域网 P2P |
| dev4 | 成员 D | persistence：文件读写 / 存档 / 历史记录 |

`main` 为汇总版本，各分支改完发 Pull Request 合并。

## 提交方式（分两次上传到 dev2）

为便于手动上传，本次 client 模块拆成两包，按顺序提交：

| 次序 | 内容 | 文件 |
|---|---|---|
| 第 1 次 | 文档 + 基础页面 | `docs/开发进度.md`、`client/Theme.h`、`MazeView.h/.cpp`、`MenuPage.h/.cpp`、`SinglePage.h/.cpp`、`RecordsPage.h/.cpp` |
| 第 2 次 | 联机页面 + 总控 | `client/LevelSelectPage.h/.cpp`、`LobbyPage.h/.cpp`、`BattlePage.h/.cpp`、`MainWindow.h/.cpp`、`main.cpp` |

两包都按仓库原有相对路径组织（`client/...`、`docs/...`），上传时保持目录结构不要改。
