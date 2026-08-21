# BSP Buildroot — Development Diary

---
## 2026-06-03

### What I did today

- **Remove trailing image tag from build_rootfs.md** — clean up leftover `<img>` element and blank line at end of file that were no longer needed
  Removed `<img width="100%" src="./Photos/output_images.png">` and the preceding blank line from the bottom of `Document/build_rootfs.md`.

- **Fix README table formatting** — correct trailing whitespace in the Version Matrix row for `msi-v1.1-20260602` to maintain consistent column alignment
  Updated `README.md` Version Matrix table: trimmed extra spaces after the FTP link and aligned the `Notes` column text for the `msi-v1.1-20260602` row.

<details>
<summary>中文</summary>

- **移除 build_rootfs.md 末尾的圖片標籤** — 清除不再需要的 `<img>` 元素與空行
  刪除 `Document/build_rootfs.md` 最後的 `<img width="100%" src="./Photos/output_images.png">` 與前一行空行。

- **修正 README 表格格式** — 修正 `msi-v1.1-20260602` 版本列末尾多餘空白，維持欄位對齊一致性
  更新 `README.md` Version Matrix 表格：去除 FTP 連結後的多餘空白，對齊 `Notes` 欄文字。

</details>

### Problems encountered / How I solved them
- No issues today.

<details>
<summary>中文</summary>

- 今天沒有遇到問題。

</details>

### What to do tomorrow
- .

---
## 2026-06-02

### What I did today

- **Created `msi_build.sh` as the new Buildroot build entry point** — Moved versioned image copy and
  build summary from the Makefile into a dedicated shell script, matching the pattern used by the
  Kernel module. Wraps `make target-post-image`, copies `rootfs-<version>.squashfs`, and prints a
  formatted summary with MD5 checksums.
  Fixed a parsing bug where `eval` failed on `OS_NAME = MSI Buildroot` (shell treated `Buildroot` as
  a command); replaced with a `read_mk_var` grep function and shell string substitution
  `"${OS_VERSION_ID//\$(OS_VERSION)/$OS_VERSION}"` to handle makefile variable references.

- **Created `version.mk` for Buildroot rootfs OS identity** — Defines `OS_NAME`, `OS_VERSION`,
  `OS_ID`, and `OS_VERSION_ID`. Set `OS_VERSION_ID = $(OS_VERSION)` to avoid duplication.
  Removed the equivalent custom block from the Buildroot `Makefile`.

- **Added U-Boot version reading mechanism to rootfs** — Created init script
  `board/vatics/leipzig/rootfs-overlay/etc/init.d/S00uboot-version` that runs at every boot,
  locates the U-Boot MTD partition via `/proc/mtd`, extracts the version string using `strings`,
  and writes it to `/tmp/uboot-version`. Created symlink `etc/uboot-version → /tmp/uboot-version`
  in the overlay (squashfs is read-only; `/tmp` tmpfs is the only writable location).

- **Updated `build_rootfs.md`** — Changed step 10 from `make target-post-image` to `./msi_build.sh`,
  added a Path column to the output file table, and added a note that steps 8–9 are first-time only.

- **Created `check_uboot_version.md`** — Documents the U-Boot version reading mechanism, the overlay
  files involved, one-time setup steps, and how to read the version on the target device.

<details>
<summary>中文</summary>

- **建立 `msi_build.sh` 作為 Buildroot 新的 build 入口** — 將版本化 image 複製與 build summary 從
  Makefile 移至獨立 shell script，與 Kernel 模組的做法一致。包裝 `make target-post-image`，
  複製 `rootfs-<版本>.squashfs`，並印出含 MD5 的格式化摘要。
  修正 `eval` 解析 `OS_NAME = MSI Buildroot`（含空格）時把 `Buildroot` 當成指令執行的 bug；
  改用 `read_mk_var` grep 函式加 shell 字串替換來展開 makefile 變數引用。

- **建立 Buildroot rootfs 的 `version.mk`** — 定義 `OS_NAME`、`OS_VERSION`、`OS_ID`、`OS_VERSION_ID`。
  使用 `OS_VERSION_ID = $(OS_VERSION)` 避免重複。同步從 Buildroot `Makefile` 移除對應的自訂區塊。

- **在 rootfs 加入讀取 U-Boot 版本的機制** — 建立 init script
  `board/vatics/leipzig/rootfs-overlay/etc/init.d/S00uboot-version`，每次開機執行，
  透過 `/proc/mtd` 找到 U-Boot MTD partition，用 `strings` 指令取出版本字串，
  寫入 `/tmp/uboot-version`。在 overlay 建立 symlink `etc/uboot-version → /tmp/uboot-version`
  （squashfs 唯讀，只有 `/tmp` tmpfs 可寫）。

- **更新 `build_rootfs.md`** — 步驟 10 改為 `./msi_build.sh`，輸出檔案表格加入 Path 欄位，
  步驟 8–9 加上僅第一次需要執行的備註。

- **建立 `check_uboot_version.md`** — 說明 U-Boot 版本讀取機制、overlay 檔案、一次性設定步驟
  以及在目標裝置上查看版本的方法。

</details>

### Problems encountered / How I solved them
- **`./msi_build.sh: Buildroot: command not found`**: The `eval` approach to read `version.mk`
  treated `MSI Buildroot` (a value with spaces) as a command invocation after `OS_NAME=MSI`.
  Fixed by replacing `eval` with a `read_mk_var` grep function; expanded `$(OS_VERSION)` references
  using bash string substitution `"${VAR//\$(OTHER)/$OTHER}"` instead of invoking `make`.

- **`/etc/uboot-version: Read-only file system`**: The rootfs squashfs is mounted read-only, so
  the init script could not write directly to `/etc/uboot-version`. Fixed by writing to
  `/tmp/uboot-version` (tmpfs, always writable) and replacing the regular file in the overlay with
  a symlink pointing there.

<details>
<summary>中文</summary>

- **`./msi_build.sh: Buildroot: command not found`**：`eval` 方式讀取 `version.mk` 時，
  `OS_NAME = MSI Buildroot` 含空格，導致 shell 把 `Buildroot` 當成指令執行。
  改用 `read_mk_var` grep 函式讀取；`$(OS_VERSION)` 引用改用 bash 字串替換展開，不再呼叫 `make`。

- **`/etc/uboot-version: Read-only file system`**：rootfs squashfs 唯讀，init script 無法直接寫入
  `/etc/uboot-version`。改為寫入 `/tmp/uboot-version`（tmpfs，永遠可寫），並在 overlay 將原本的
  檔案換成指向 `/tmp/uboot-version` 的 symlink。

</details>

### What to do tomorrow
- .

---