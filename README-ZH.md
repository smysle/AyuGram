# AyuGram

![AyuGram 徽标](.github/AyuGram.png) ![AyuChan](.github/AyuChan.png)

[ [English](README.md) | **简体中文** ]

基于 **Telegram Desktop 7.4.6** 的独立增强版 **AyuGram Desktop**，在完整保留 AyuGram 核心能力的基础上，新增了 LLM / DeepL 翻译管线、密钥隔离的差量配置备份、聊天管理与安全防护、可配置链接预览与追踪参数清理，以及跨平台性能优化和自动化 Release 构建。

> 本仓库（`smysle/AyuGram`）为独立维护版本，基于上游 [AyuGram Desktop](https://github.com/AyuGram/AyuGramDesktop) 与 [Telegram Desktop](https://github.com/telegramdesktop/tdesktop) 源码构建。

## 功能特性

### AyuGram 核心功能

- **灵活幽灵模式（Ghost Mode）**：细粒度控制已读回执、动态已看、在线状态、上传进度、上线后自动发送离线包、定时/静音发送等行为
- **防撤回与消息历史**：基于 SQLite 本地保存已删除与已编辑的消息历史
- **消息过滤**：支持按会话或全局配置正则表达式与关键词过滤规则
- **外观与隐私定制**：自定义字体、主播模式（Streamer Mode）、本地 Telegram Premium、Material 风格开关、多套自定义应用图标与界面美化
- **macOS 交互增强**：支持触控板重按（Force Click）预览媒体与快捷回应

关于上游 AyuGram 的通用使用说明，可参阅上游 [AyuGram 文档](https://docs.ayugram.one/desktop/)。

### 本版本新增与增强

- **全面升级的翻译管线**
  - **新增 DeepL 与 LLM 翻译引擎**：在原有 Telegram、Google、Yandex、Native 之外，新增 **DeepL**（支持 Free API、Pro API、自定义 DeepLX 接口及正式程度设置）与 **LLM**（支持 OpenAI Chat Completions、OpenAI Responses API、Anthropic Messages 及自定义 Endpoint）
  - **LLM 高级能力**：支持英文逗号分隔的多 API Key 轮询、自定义 Temperature 与可选自定义提示词、可选携带上下文消息、自动拉取 `/models` 模型列表及内置连通性测试
  - **双语对照与草稿翻译**：支持在译文下方/内联保留原文（**Keep Original Text**），并可在输入框发送菜单中直接调用 **Translate Draft** 翻译草稿
  - **格式保留与代理适配**：采用 UTF-16 实体保留 HTML 编解码器（翻译后保留链接、加粗/斜体、代码、剧透与自定义表情），HTTP 请求自动遵循客户端已配置的 SOCKS5 / HTTP / 系统代理
- **密钥隔离的配置备份**
  - **差量 JSON 导出与导入**：仅导出与默认值不同的配置项，导入时自动校验并提示是否需要重启生效
  - **独立密钥存储**：DeepL 与 LLM 的 API Key 单独保存在 `tdata/ayu_secrets.json`（Unix 平台权限为 `0600`），**永远不会**被包含在导出的配置文件中
- **聊天、管理与安全工具**
  - **隐藏对已拉黑用户的回复**：纯本地解析并隐藏回复对象为已拉黑或影子屏蔽用户的入站消息，不触发额外网络请求
  - **过滤正则 ReDoS 预警**：保存过滤规则前自动探测可能导致灾难性回溯的正则表达式并弹窗提示
  - **按时间范围批量删除己方消息**：支持按最近 24 小时、7 天、30 天或全部时间批量删除自己在当前会话发送的消息
  - **快捷上下文操作**：支持聊天/头像右键快速管理操作、消息右键**设置提醒（Set Reminder）**以及右键直接**删除已下载文件（Delete Downloaded File）**
  - **信息展示与下载防护**：支持显示转发消息的原始发送时间、投票前查看投票人数，以及拦截高风险文件的自动下载
- **URL 清理与链接预览规则**
  - **URL 追踪参数清理**：自动剥离链接中的追踪查询参数
  - **可配置链接预览改写规则**：支持精确域名匹配和有界 ICU 正则改写规则（`host=replacement` 或 `regex:pattern=replacement`），内置规则编辑器与一键恢复默认
- **性能与工程质量改进**
  - 优化 AyuGram SQLite 数据库读写、正则过滤热路径、后台工作线程、设置持久化及 MessageShot 预览开销
  - 修复 GCC、MSVC 与 Apple Clang 下的严格警告（`-Werror` / `/WX`）编译问题

<details>
  <summary><strong>界面预览</strong></summary>
  <table>
    <tr>
      <td><img src=".github/demos/demo1.png" width="268" alt="偏好设置"></td>
      <td><img src=".github/demos/demo2.png" width="268" alt="AyuGram 选项"></td>
      <td><img src=".github/demos/demo3.png" width="268" alt="消息过滤"></td>
    </tr>
    <tr>
      <td><img src=".github/demos/demo4.png" width="268" alt="外观设置"></td>
      <td><img src=".github/demos/demo5.png" width="268" alt="会话界面"></td>
    </tr>
  </table>
</details>

## 下载安装

预编译的 Release 安装包与 `SHA256SUMS.txt` 校验文件发布在 [Releases 页面](https://github.com/smysle/AyuGram/releases)。

> **更新说明**：本仓库的 Release 构建默认关闭内置自动更新（`DESKTOP_APP_DISABLE_AUTOUPDATE=ON`）。请关注 [Releases 页面](https://github.com/smysle/AyuGram/releases) 获取新版本并手动更新。

### macOS

- 下载 `AyuGram-<tag>-macos-arm64.dmg`（架构后缀随构建机架构生成，当前为 Apple Silicon `arm64`）。
- 打开 `.dmg`，将 `AyuGram.app` 拖入 `Applications` 文件夹。
- Release 安装包采用 ad-hoc 签名，未经过 Apple 开发者公证。如首次启动被系统门禁拦截，可在 **系统设置 → 隐私与安全性** 中允许打开，或在终端执行：

```bash
xattr -dr com.apple.quarantine /Applications/AyuGram.app
```

### Windows (x64)

- 下载 `AyuGram-<tag>-windows-x64.zip`。
- 解压压缩包（解压后会生成 `AyuGram/` 目录），运行 `AyuGram\AyuGram.exe`。
- 请保留 `AyuGram.exe` 同级的 `modules/` 目录，不要单独移动主程序。

### Linux (x64)

- 下载 `AyuGram-<tag>-linux-x64.tar.gz`。
- 解压压缩包（解压后会生成 `AyuGram/` 目录），运行 `./AyuGram/AyuGram`。
- 请保持 `AyuGram` 同级的 `TelegramHelpers/` 子目录（内含 `TelegramWidgetHelper`）完整且未被修改，运行时会校验该辅助程序的完整性。

### 校验文件完整性

可使用同一版本发布的 `SHA256SUMS.txt` 校验已下载安装包：

```bash
# macOS
shasum -a 256 -c SHA256SUMS.txt --ignore-missing

# Linux
sha256sum -c SHA256SUMS.txt --ignore-missing
```

> **关于第三方包管理器**：Winget、Scoop、Homebrew Cask、AUR、Nixpkgs、RPM Fusion、Flatpak 等渠道分发的是上游 `AyuGram/AyuGramDesktop`，并非本仓库的独立增强版。

## 从源码构建与 Release CI

### 本地构建

请参考本仓库对应平台的构建文档（并按 [docs/api_credentials.md](docs/api_credentials.md) 申请自己的 Telegram API 凭据）：

- macOS：[docs/building-mac.md](docs/building-mac.md)
- Windows：[docs/building-win.md](docs/building-win.md)
- Linux：[docs/building-linux.md](docs/building-linux.md)

### GitHub Actions 自动发版

跨平台 Release 构建定义在 [.github/workflows/release.yml](.github/workflows/release.yml)，支持推送 `v*` 标签或手动触发 `workflow_dispatch`：

- 请在 **Repository Settings → Secrets and variables → Actions** 中配置自己的 `TDESKTOP_API_ID` 与 `TDESKTOP_API_HASH`（申请方式见 [docs/api_credentials.md](docs/api_credentials.md)）。
- 如果未配置上述 Secrets，工作流会自动回退到 Telegram Desktop 开源 API 凭据；用于正式分发或个人长期构建时，建议配置自己的凭据。
- 工作流会在 macOS、Windows x64 与 Linux x64 三端并行完成 Release 构建，自动生成 `SHA256SUMS.txt` 并发布至 GitHub Releases。

## 致谢

### 上游项目

- [AyuGram Desktop](https://github.com/AyuGram/AyuGramDesktop)（`@Radolyn`）
- [Telegram Desktop](https://github.com/telegramdesktop/tdesktop)
- [Kotatogram](https://github.com/kotatogram/kotatogram-desktop)
- [64Gram](https://github.com/TDesktop-x64/tdesktop)
- [Forkgram](https://github.com/forkgram/tdesktop)

### 使用的开源库与图标

- [JSON for Modern C++](https://github.com/nlohmann/json)
- [SQLite](https://github.com/sqlite/sqlite)
- [sqlite_orm](https://github.com/fnc12/sqlite_orm)
- [ICU](https://github.com/unicode-org/icu)（位于 `Telegram/lib_icu` 的内置正则引擎）
- [androidx sources](https://github.com/androidx/androidx)
- [Solar Icon Set](https://www.figma.com/community/file/1166831539721848736)

## 开源许可

本项目遵循 **GNU General Public License v3.0 或更高版本**（附带 OpenSSL 链接例外条款），详见 [LICENSE](LICENSE) 与 [LEGAL](LEGAL)。
