# mdutils

`mdutils` is a small collection of Markdown-focused CLI tools.
Current primary tool: `md-reindex`.

## Repository layout

- `src/` - source code for apps and shared pieces
- `tests/` - unit tests (`*_unit.c`) using the Check framework
- `debian/` - Debian packaging metadata
- `meson.build` - top-level build definition and helper targets

## `md-reindex`

Re-index Markdown heading numbers in-place, to stdout, or into an output directory.

```bash
md-reindex [OPTION]... [FILE]...
```

Input behavior:

- No file args, or exactly one file arg `-`: read from `stdin`.
- With file args: process each file in command-line order.

Output behavior:

- Default: write changes back to the same file.
- `-c`, `--stdout`: write processed content to `stdout`.
- `-o`, `--outdir DIR`: write processed files into `DIR` (same basename).
- `-k`, `--backup`: when writing files, keep `<target>.bak`.

Other options:

- `-v`, `--verbose`
- `-q`, `--quiet`
- `-h`, `--help`
- `--version`

### Re-index rules

- Supports prefix-number titles:
  - `# 1. title`
  - `# 1.1 title`
  - `# 1.1. title`
- Supports suffix-number titles:
  - `# title 1`
  - `# title 1.1`
- A number is treated as an index only when a pattern is detected in that heading level.
  - Example: single `# 3 persons in the park` is not treated as index.
  - But in a sequence like `# chapter 3`, `# chapter 4`, numbers are treated as index.
- When a heading level changes, deeper levels reset:
  - changing `#` resets `##`/`###`/...
  - changing `##` resets `###`/...

### Example

Input:

```markdown
## 1. section
## 3. section
```

Output:

```markdown
## 1. section
## 2. section
```

## Build and test

### Build dependencies

```bash
sudo apt install meson ninja-build gcc pkg-config check
```

### Configure and build

Use the absolute build directory `/build`:

```bash
meson setup /build
ninja -C /build
```

### Run tests

```bash
meson test -C /build
```

Main tests are in `tests/md-reindex_test.c` and run via Meson + Check.

## i18n (gettext)

`md-reindex` uses gettext translations under `po/` (`*.po` + generated `.mo` files).

- Installed runtime loads translations from system locale dir.
- Dev runtime (`/build/md-reindex`) prefers project-local translations from `/build/po` if present.

### Sync translation catalogs

Use `posync` to update catalogs from current source strings:

```bash
ninja -C /build posync
```

`posync` will:

- add missing messages into each language from `po/LINGUAS`
- remove obsolete messages no longer used in source

### Build translation files

```bash
ninja -C /build
```

### Quick locale testing

Prefer `LANGUAGE=<lang>` for predictable gettext selection in dev shells:

```bash
LANGUAGE=ja /build/md-reindex -h
LANGUAGE=zh_CN /build/md-reindex -h
```

`LANG=<lang>.<encoding>` may depend on whether that locale is generated on your system.

## Install / symlink helpers

Normal install:

```bash
meson install -C /build
```

Debug symlink workflow (under configured prefix):

```bash
ninja -C /build install-symlinks
ninja -C /build uninstall-symlinks
```

## Debian package

```bash
dpkg-buildpackage -us -uc
```

## License

Copyright (C) 2026 Lenik <mdutils@bodz.net>

Licensed under **AGPL-3.0-or-later**.  
This project explicitly opposes AI exploitation and AI hegemony, and rejects
mindless MIT-style licensing and politically naive BSD-style licensing.  
See `LICENSE` for the full text and supplemental project terms.
