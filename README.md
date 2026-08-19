# AI 智能聊天助手

基于 Qt 6 + C++ 开发的智能聊天桌面应用，集成 DeepSeek 大语言模型，支持人机混合聊天、情感分析、实时翻译、智能回复建议等功能。

## 功能特性

- **AI 智能对话**：接入 DeepSeek API，支持多轮连贯对话
- **SSE 流式输出**：AI 回复实时逐字渲染，打字机效果
- **TCP 网络聊天**：支持客户端-服务器架构的实时聊天
- **情感分析**：自动识别消息情感倾向（正面/负面/中性）
- **实时翻译**：自动中英文互译，消除语言障碍
- **智能回复建议**：AI 自动生成回复选项，点击即可发送
- **Markdown 渲染**：AI 回复支持 Markdown 格式排版
- **SQLite 持久化**：聊天记录自动保存到本地数据库
- **微信风格界面**：聊天气泡界面，Enter 发送 / Shift+Enter 换行

## 技术栈

- **开发语言**：C++17
- **GUI 框架**：Qt 6.11.1 (Widgets)
- **构建系统**：CMake 3.16+
- **编译器**：MSVC 2022 (64-bit)
- **AI 服务**：DeepSeek API (REST API + SSE)
- **数据库**：SQLite (Qt6::Sql)
- **网络通信**：Qt6::Network (TCP + HTTPS)

## 项目结构

```
work2/
├── main.cpp              # 程序入口
├── widget.h / widget.cpp # 主窗口（UI、聊天、AI 功能）
├── chatserver.h / chatserver.cpp  # TCP 聊天服务器
├── CMakeLists.txt        # CMake 构建配置
├── config.ini.example    # 配置文件模板（不含真实密钥）
└── .gitignore            # Git 忽略规则
```

## 快速开始

### 1. 环境要求

- Windows 10/11 (64-bit)
- Qt 6.11.1 (MSVC 2022 64-bit)
- CMake 3.16+
- [DeepSeek API 密钥](https://platform.deepseek.com/)

### 2. 编译运行

```bash
# 克隆仓库
git clone <你的仓库地址>
cd work2

# 使用 Qt Creator 打开 CMakeLists.txt
# 或命令行编译：
mkdir build && cd build
cmake .. -G "Ninja" -DCMAKE_PREFIX_PATH="D:/Qt/6.11.1/msvc2022_64"
cmake --build . --config Release
```

### 3. 配置 API 密钥

```bash
# 复制配置文件模板
copy config.ini.example config.ini

# 编辑 config.ini，填入你的 API 密钥
# api_key=sk-你的真实密钥
```

### 4. 运行程序

在 Qt Creator 中按 `Ctrl+R` 运行，或直接执行编译生成的 `work2.exe`。

## 打包分发

```bash
# Release 编译后，使用 windeployqt 收集依赖
windeployqt --release work2.exe

# 将生成的文件夹压缩为 zip 即可分发
# 注意：config.ini 中的 API 密钥需要用户自行填写
```

## 注意事项

- **请勿将 `config.ini` 中的真实 API 密钥上传到公开仓库**，本项目已提供 `config.ini.example` 作为模板
- 首次运行程序会自动创建 `chat.db` 数据库文件
- TCP 聊天功能需要至少两个客户端连接同一服务器

## 许可证

本项目仅供学习交流使用。
