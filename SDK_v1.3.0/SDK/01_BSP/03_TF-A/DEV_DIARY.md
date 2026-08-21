# BSP TF-A — Development Diary

---
## 2026-06-03

### What I did today

- **Create initial TF-A README with Release section** — establish the TF-A module documentation
  with a Release / Version Matrix page that tracks pre-built BL2 and BL31 binaries provided
  by Kneron. Added `README.md` with ⚡ BL2 and 🛡️ BL31 sub-tables; added banner image at
  `Photos/tf-a_banner.png`.

- **Add .gitignore to exclude TF-A source tree** — the TF-A source tree is managed separately
  (archived as `TF-A_v1.4.6.tar.gz`) and should not be tracked in this repo.
  Added `01_BSP/03_TF-A/.gitignore` with rule `TF-A/`.

- **Add 🧩 BLX sub-table to README Release section** — extend the Version Matrix with a BLX
  bootloader stage sub-table, parallel to the existing BL2 and BL31 tables. Added first entry:
  `signed_2k_blx_dq_swap_1_standard.bin` (Kneron pre-built) with FTP link to
  `/funtoro/NAS/MS5T09/Image/TF-A/BLX/Kenron_Prebuilt/`.

<details>
<summary>中文</summary>

- **建立 TF-A 初始 README 與 Release 區塊** — 建立 TF-A 模組的版本管理文件，
  以 Release / Version Matrix 頁面記錄 Kneron 提供的 pre-built BL2 與 BL31 二進位檔。
  新增 `README.md`，包含 ⚡ BL2 與 🛡️ BL31 子表；新增 banner 圖片 `Photos/tf-a_banner.png`。

- **新增 .gitignore 排除 TF-A 原始碼目錄** — TF-A 原始碼以獨立壓縮檔管理
  （`TF-A_v1.4.6.tar.gz`），不納入本 repo 追蹤。
  新增 `01_BSP/03_TF-A/.gitignore`，設定規則 `TF-A/`。

- **在 README Release 區塊新增 🧩 BLX 子表** — 在現有 BL2、BL31 子表之後，
  新增 BLX bootloader stage 的 Version Matrix 子表。
  加入第一筆記錄：`signed_2k_blx_dq_swap_1_standard.bin`（Kneron pre-built），
  FTP 路徑指向 `/funtoro/NAS/MS5T09/Image/TF-A/BLX/Kenron_Prebuilt/`。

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