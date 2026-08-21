# MSI — Development Diary

---

## 2026-06-08

### What I did today

- **Initialize MSI module — add packaging script, documentation, and .gitignore** — establish the `MSI/` directory structure with the SD Card Burn-In packaging script, user manuals, release tracking document, and gitignore to exclude generated output.
  Created `MSI/Tools/MS5T09_SDCard_Burn_In/pack_ms5t09_sdcard_burn_in.sh` (16-step packaging script with ANSI color output, nested output structure `MS5T09_<DATE>_<VERSION>/`, and fixed SDK_ROOT to 3 levels up); created `MSI/Document/pack_ms5t09_sdcard_burn_in.md` as the user manual; created `MSI/Document/ms5t09_sdcard_burn_in_release.md` as the release version tracking table; moved `sdcard_burn_in_en.md` and `sdcard_burn_in_tw.md` from `Document/Burn-In/SD Card Burn-In/` to `MSI/Document/` with corrected image paths (`../../../Photos/` → `./Photos/`); added `MSI/.gitignore` to exclude all tool output except the script itself.

<details>
<summary>中文</summary>

- **初始化 MSI 模組 — 新增打包腳本、文件與 .gitignore** — 建立 `MSI/` 目錄結構，包含 SD Card Burn-In 打包腳本、使用說明、Release 追蹤文件與 .gitignore（排除輸出產物）。
  建立 `MSI/Tools/MS5T09_SDCard_Burn_In/pack_ms5t09_sdcard_burn_in.sh`（16 步驟打包腳本，含 ANSI 顏色輸出、巢狀輸出結構 `MS5T09_<DATE>_<VERSION>/`，修正 SDK_ROOT 為往上 3 層）；建立 `MSI/Document/pack_ms5t09_sdcard_burn_in.md` 使用手冊；建立 `MSI/Document/ms5t09_sdcard_burn_in_release.md` Release 版本追蹤表；將 `sdcard_burn_in_en.md` 與 `sdcard_burn_in_tw.md` 從 `Document/Burn-In/SD Card Burn-In/` 移至 `MSI/Document/`，並修正圖片路徑（`../../../Photos/` → `./Photos/`）；新增 `MSI/.gitignore` 排除工具輸出目錄但保留腳本本身。

</details>

### Problems encountered / How I solved them
- **Wrong SDK_ROOT depth**: Script initially used `/../..` (2 levels up from `MSI/Tools/MS5T09_SDCard_Burn_In/`), resolving to `MSI/` instead of the SDK root. Fixed by changing to `/../../..` (3 levels up).

<details>
<summary>中文</summary>

- **SDK_ROOT 層數錯誤**：腳本原本用 `/../..`（從 `MSI/Tools/MS5T09_SDCard_Burn_In/` 往上 2 層），指向 `MSI/` 而非 SDK 根目錄。改為 `/../../..`（往上 3 層）修正。

</details>

### What to do tomorrow
- .

---