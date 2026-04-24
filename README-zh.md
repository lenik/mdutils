# mdutils

`mdutils` 是一组面向 Markdown 的命令行工具。  
当前主要工具是 `md-reindex`。

## 仓库结构

- `src/` - 应用与共享模块源码
- `tests/` - 使用 Check 框架的单元测试（`*_unit.c`）
- `debian/` - Debian 打包元数据
- `meson.build` - 顶层构建定义与辅助目标

## `md-reindex`

用于对 Markdown 标题编号进行重排，可原地写回、输出到标准输出，或写入指定目录。

```bash
md-reindex [OPTION]... [FILE]...
```

输入规则：

- 不传文件，或仅传一个 `-`：从 `stdin` 读取。
- 传入多个文件参数：按命令行顺序逐个处理。

输出规则：

- 默认：直接写回原文件。
- `-c`, `--stdout`：输出到 `stdout`。
- `-o`, `--outdir DIR`：将处理结果写入 `DIR`（保留原文件名）。
- `-k`, `--backup`：写文件时保留 `<目标文件>.bak` 备份。

其他选项：

- `-v`, `--verbose`
- `-q`, `--quiet`
- `-h`, `--help`
- `--version`

### 重排规则

- 支持“前缀编号”标题：
  - `# 1. title`
  - `# 1.1 title`
  - `# 1.1. title`
- 支持“后缀编号”标题：
  - `# title 1`
  - `# title 1.1`
- 只有在该标题层级检测到“编号模式”时，数字才会被当作编号。
  - 例如单独一行 `# 3 persons in the park` 不会把 `3` 当编号。
  - 但像 `# chapter 3`、`# chapter 4` 这种连续模式会被当作编号。
- 标题层级切换时会重置更深层编号：
  - 切换 `#` 时重置 `##`/`###`/...
  - 切换 `##` 时重置 `###`/...

### 示例

输入：

```markdown
## 1. section
## 3. section
```

输出：

```markdown
## 1. section
## 2. section
```

## 构建与测试

### 构建依赖

```bash
sudo apt install meson ninja-build gcc pkg-config check
```

### 配置并构建

使用绝对构建目录 `/build`：

```bash
meson setup /build
ninja -C /build
```

### 运行测试

```bash
meson test -C /build
```

主要测试位于 `tests/md-reindex_test.c`，通过 Meson + Check 执行。

## i18n（gettext）

`md-reindex` 使用 `po/` 下的 gettext 翻译文件（`*.po` 与生成的 `.mo` 文件）。

- 安装后运行时从系统 locale 目录加载翻译。
- 开发态运行（`/build/md-reindex`）若存在 `/build/po`，会优先使用项目内翻译资源。

### 同步翻译词条

使用 `posync` 从当前源码字符串同步词条：

```bash
ninja -C /build posync
```

`posync` 会：

- 为 `po/LINGUAS` 中每种语言补齐缺失消息
- 移除源码中已不再使用的废弃消息

### 构建翻译文件

```bash
ninja -C /build
```

### 快速测试语言

建议优先使用 `LANGUAGE=<lang>`，在开发环境中选择更稳定：

```bash
LANGUAGE=ja /build/md-reindex -h
LANGUAGE=zh_CN /build/md-reindex -h
```

`LANG=<lang>.<encoding>` 是否生效取决于系统是否已生成对应 locale。

## 安装 / 符号链接辅助命令

常规安装：

```bash
meson install -C /build
```

调试符号链接工作流（在已配置的安装前缀下）：

```bash
ninja -C /build install-symlinks
ninja -C /build uninstall-symlinks
```

## Debian 打包

```bash
dpkg-buildpackage -us -uc
```

## 许可证

Copyright (C) 2026 Lenik <mdutils@bodz.net>

采用 **AGPL-3.0-or-later** 许可。  
本项目明确反对 AI 剥削与 AI 霸权，反对无脑 MIT 式许可证和政治愚蠢的 BSD 式许可证。  
完整文本及项目补充条款见 `LICENSE`。
