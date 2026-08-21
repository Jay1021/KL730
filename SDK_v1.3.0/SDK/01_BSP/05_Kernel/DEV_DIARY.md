# BSP Kernel — Development Diary

---

## 2026-06-02

### What I did today

- **Inject kernel version via `version.mk`** — decouples version management from `Makefile`
  so the version string can be updated without touching core build files; changed `VERSION`,
  `PATCHLEVEL`, `SUBLEVEL` to `?=` defaults (6.1.0) and added `-include version.mk` at the
  top of `Kernel/Makefile`; also removed the `-$(ABI)` suffix from `KBUILD_BUILD_TIMESTAMP`
  to simplify the build timestamp format.

- **Update DTB model string and rename include** — aligns the DTB identity string with the
  new version convention; updated `model` in `leipzig-msi-5t09.dtsi` to
  `"Leipzig SoC - msi-v1.0-20260528"`; changed `#include` in `leipzig-msi-5t09.dts` from
  the old version-stamped `"leipzig-msi-5t09-v6.1.42.1-msi-2.dtsi"` to the canonical
  `"leipzig-msi-5t09.dtsi"`; also updated the old dtsi model string to `"Leipzig SoC - msi-v1.0"`.

- **Rewrite `README.md`** — replaced the old plain build instruction page with a structured
  README containing Release Version Matrix (🐧 Kernel + 🌲 DTB), DTB Comparison table, and
  Document section; matches the formatting convention used by BSP Buildroot and BSP U-Boot.

<details>
<summary>中文</summary>

- **透過 `version.mk` 注入 kernel 版本號** — 將版本管理與 `Makefile` 解耦，版本字串可在不動
  核心 build 檔案的情況下更新；將 `VERSION`、`PATCHLEVEL`、`SUBLEVEL` 改為 `?=` 預設值（6.1.0），
  並在 `Kernel/Makefile` 頂端加入 `-include version.mk`；同時移除 `KBUILD_BUILD_TIMESTAMP` 中的
  `-$(ABI)` 後綴以簡化 build timestamp 格式。

- **更新 DTB model 字串並重新命名 include** — 將 DTB 識別字串與新版本命名規則對齊；
  將 `leipzig-msi-5t09.dtsi` 中的 `model` 更新為 `"Leipzig SoC - msi-v1.0-20260528"`；
  將 `leipzig-msi-5t09.dts` 的 `#include` 從舊版本標記檔名 `"leipzig-msi-5t09-v6.1.42.1-msi-2.dtsi"`
  改為正式名稱 `"leipzig-msi-5t09.dtsi"`；同時更新舊 dtsi 的 model 字串為 `"Leipzig SoC - msi-v1.0"`。

- **改寫 `README.md`** — 將舊的純 build 說明頁面替換為結構化 README，包含 Release Version Matrix
  （🐧 Kernel + 🌲 DTB）、DTB Comparison 表格與 Document 區塊；格式與 BSP Buildroot 和 BSP U-Boot 一致。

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