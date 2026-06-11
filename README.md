# AI 编程学习与代码诊断智能体

这是一个基于 **Qt 6 Widgets + C++ + SQLite** 的桌面端 AI 学习助手项目，适合课程设计、毕业设计或 Qt 综合实践展示。项目围绕“面试刷题、AI 讲解、代码诊断、学习记录”形成完整学习闭环。

当前分支新增项目目录：`QT_AI/`

## 展示图片

### 学习概览

![学习概览](docs/images/home-overview.svg)

### 面试刷题

![面试刷题](docs/images/question-practice.svg)

### AI 代码诊断

![AI 代码诊断](docs/images/code-diagnosis.svg)

### 历史记录与错题本

![历史记录与错题本](docs/images/history-review.svg)

## 功能特性

- 面试刷题：内置算法、C++ 基础、操作系统、计算机网络、数据库 5 个板块，每个板块 10 道题。
- AI 讲解：根据题目、参考答案和用户答案生成结构化讲解。
- 代码诊断：支持 C++、Python、Java、SQL 等代码片段的静态分析和优化建议。
- 学习记录：使用 SQLite 保存练习记录、错题和诊断历史。
- 学习建议：根据练习次数、正确率和薄弱分类生成复习建议。
- 演示模式：未配置 API Key 时自动返回本地模拟 AI 结果，保证离线也能演示主流程。

## 技术架构

```text
QT_AI/
+-- main.cpp                  # Qt 程序入口
+-- mainwindow.h/.cpp/.ui     # 主窗口、导航和四个功能页面
+-- models.h                  # 题目、练习记录、诊断记录等数据结构
+-- databasemanager.*         # SQLite 建表、题库初始化、历史记录读写
+-- aiclient.*                # 云端 AI API 调用与演示模式
+-- promptbuilder.*           # 题目讲解、代码诊断、学习建议 Prompt 构造
+-- questionservice.*         # 题库查询服务
+-- practiceservice.*         # 练习记录、错题和统计服务
+-- diagnosisservice.*        # AI 讲解、代码诊断和学习建议业务服务
+-- CMakeLists.txt            # Qt/CMake 构建配置
```

核心分层：

- UI 层：`MainWindow` 负责页面、控件、交互和状态提示。
- 业务层：`QuestionService`、`PracticeService`、`DiagnosisService` 封装学习流程。
- 数据层：`DatabaseManager` 使用 SQLite 保存题库、练习记录和诊断记录。
- AI 层：`AiClient` 使用 `QNetworkAccessManager` 调用 OpenAI 兼容接口。

## 环境要求

- Qt 6.5 或更高版本
- CMake 3.19 或更高版本
- 支持 Qt 的 C++17 编译器
- Qt 模块：`Core`、`Widgets`、`Network`、`Sql`

## 构建方式

使用 Qt Creator：

1. 打开 `QT_AI/CMakeLists.txt`
2. 选择 Qt 6 Desktop Kit
3. 点击 Configure Project
4. 构建并运行

使用命令行：

```powershell
cd QT_AI
cmake -S . -B build
cmake --build build
```

## AI API 配置

程序首页提供 AI API 设置：

- 接口地址默认使用 OpenAI 兼容格式：`https://api.openai.com/v1/chat/completions`
- 模型名称默认：`gpt-4.1-mini`
- API Key 可留空

如果 API Key 留空，程序会进入演示模式，仍然可以完成 AI 讲解、代码诊断和学习建议的流程展示。

## 运行流程

1. 进入“面试刷题”，选择分类和难度。
2. 输入自己的解题思路，保存练习记录。
3. 点击“AI 讲解”，查看解题思路、易错点和复习方向。
4. 进入“AI 代码诊断”，粘贴代码并填写问题描述。
5. 查看诊断结果，记录会自动保存。
6. 进入“历史记录”，查看练习记录、诊断历史和错题本。

## 仓库说明

本仓库默认分支已有其他 Qt 示例项目。本分支新增 `QT_AI` 项目，用于展示 AI 编程学习与代码诊断助手。
