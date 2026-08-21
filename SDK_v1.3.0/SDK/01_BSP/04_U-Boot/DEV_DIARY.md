# BSP U-Boot — Development Diary

---

## 2026-06-04

### What I did today

- **Add v20260604 MS5T09 SD Card Burn-In bootable script** — update all flashed file references
  to match the standardized output filenames of `pack_ms5t09_sdcard_burn_in.sh`, replacing
  version-embedded and old-convention names with the canonical short names.
  Created `01_BSP/04_U-Boot/U-Boot_Bootable_Script/msi_5t09_sdcard_burn_in_script/v20260604/msi_5t09_sdcard_burn_in_script_v20260604.txt`; updated BLX reference from
  `signed_2k_blx_dq_swap_1_standard-v20250611.bin` to `signed_2k_blx.bin`,
  U-Boot from `signed_u-boot_spinand0_boot.bin` to `signed_u-boot.bin`,
  env from `uboot-msi-5t09-v20260204.env` to `uboot_env_msi_5t09.env`,
  DTB from `leipzig.dtb` to `leipzig-msi-5t09.dtb`.

- **Add v20260604 MSI 5T09 SD Card Burn-in U-Boot environment** — update `boot_sd`
  script filename to align with the standardized bootable script image name from
  `pack_ms5t09_sdcard_burn_in.sh`.
  Created `01_BSP/04_U-Boot/U-Boot_Environment/msi_ms5t09_sdcard_burnin/v20260604/uboot_env_msi_5t09_sdcard_burnin_v20260604.txt`; changed `boot_sd` from loading
  `sdcard-burn-in-script.img` to `msi_5t09_sdcard_burn_in_script.img`.

<details>
<summary>中文</summary>

- **新增 v20260604 MS5T09 SD Card Burn-In bootable script** — 將所有燒錄檔案的參考名稱
  對齊 `pack_ms5t09_sdcard_burn_in.sh` 的標準輸出檔名，取代舊版帶版本號與舊命名規範的檔名。
  建立 `01_BSP/04_U-Boot/U-Boot_Bootable_Script/msi_5t09_sdcard_burn_in_script/v20260604/msi_5t09_sdcard_burn_in_script_v20260604.txt`；BLX 改為 `signed_2k_blx.bin`、
  U-Boot 改為 `signed_u-boot.bin`、env 改為 `uboot_env_msi_5t09.env`、
  DTB 改為 `leipzig-msi-5t09.dtb`。

- **新增 v20260604 MSI 5T09 SD Card Burn-in U-Boot environment** — 將 `boot_sd`
  所載入的 script 檔名對齊 `pack_ms5t09_sdcard_burn_in.sh` 的標準輸出命名。
  建立 `01_BSP/04_U-Boot/U-Boot_Environment/msi_ms5t09_sdcard_burnin/v20260604/uboot_env_msi_5t09_sdcard_burnin_v20260604.txt`；`boot_sd` 改從載入
  `sdcard-burn-in-script.img` 為 `msi_5t09_sdcard_burn_in_script.img`。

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

## 2026-06-03

### What I did today

- **Preserve prebuilt tools in `U-Boot/tools/prebuilt/`** — prevent `mkenvimage` and `mkimage` from being deleted after `make clean` by copying them to a dedicated `prebuilt/` folder outside the build output tree.
  Created `01_BSP/04_U-Boot/U-Boot/tools/prebuilt/mkenvimage` and `mkimage`; updated `msi_build_env.sh` and new `msi_generate_bootable_script_image.sh` to reference this path.

- **Rename env files to underscore convention** — standardize naming from hyphen (`msi-ms5t09`) to underscore (`msi_ms5t09`) for consistency with the `uboot_env_*.txt` prefix required by `msi_build_env.sh`.
  Deleted old `msi-ms5t09/` and `msi-ms5t09-sdcard-burnin/` directories; added `msi_ms5t09/` and `msi_ms5t09_sdcard_burnin/`; updated scan pattern in `msi_build_env.sh` from `uboot-env-*.txt` to `uboot_env_*.txt`; added `chmod 777` on output `.env` and `build_info.txt`.

- **Add `msi_generate_bootable_script_image.sh`** — new build script for compiling U-Boot bootable script `.txt` files into `.img` images using prebuilt `mkimage`, modeled after `msi_build_env.sh`.
  Created `01_BSP/04_U-Boot/U-Boot_Bootable_Script/msi_generate_bootable_script_image.sh`; added example SD card burn-in script at `sdcard_burn_in_script/v20260603/`.

- **Add `🖥️ U-Boot Bootable Script Image` section to README** — document the new `v20260603` bootable script image release; update Environment FTP links to underscore-named paths; rename doc link to `build_uboot_env.md`.
  Updated `01_BSP/04_U-Boot/README.md`.

- **Rewrite and rename `uboot_env.md` → `build_uboot_env.md`** — align structure with `generate_uboot_bootable_script_image.md`: Docker setup steps, naming convention note, `msi_build_env.sh` link, generic output template with file table and `build_info.txt` block.
  Renamed and restructured `01_BSP/04_U-Boot/Document/uboot_env.md`.

- **Create `generate_uboot_bootable_script_image.md`** — new step-by-step guide for generating bootable script images using `msi_generate_bootable_script_image.sh`, including Docker setup, naming convention, and output structure.
  Created `01_BSP/04_U-Boot/Document/generate_uboot_bootable_script_image.md`.

- **Improve `build_uboot.md`** — add Docker screenshot images and hyperlink to `msi_build.sh` in step 9.
  Updated `01_BSP/04_U-Boot/Document/build_uboot.md`.

<details>
<summary>中文</summary>

- **新增 `U-Boot/tools/prebuilt/` 保留預編譯工具** — 將 `mkenvimage` 與 `mkimage` 複製至 `prebuilt/` 資料夾，避免 `make clean` 後工具消失。
  建立 `01_BSP/04_U-Boot/U-Boot/tools/prebuilt/` 下兩個執行檔；更新 `msi_build_env.sh` 與 `msi_generate_bootable_script_image.sh` 的工具路徑。

- **env 檔案重新命名為底線規範** — 目錄與檔名從連字號（`msi-ms5t09`）統一改為底線（`msi_ms5t09`），符合 `msi_build_env.sh` 的掃描規則。
  刪除舊目錄；新增底線命名目錄；更新 `msi_build_env.sh` 掃描 pattern；對輸出檔加上 `chmod 777`。

- **新增 `msi_generate_bootable_script_image.sh`** — 仿照 `msi_build_env.sh` 架構，將 `.txt` 腳本編譯成 `.img` bootable 映像的 build script。
  建立腳本並新增範例 `sdcard_burn_in_script/v20260603/`。

- **README 新增 `🖥️ U-Boot Bootable Script Image` 區塊** — 記錄 `v20260603` bootable script image 發版，更新 Environment FTP 路徑命名。
  更新 `01_BSP/04_U-Boot/README.md`。

- **改寫並重命名 `uboot_env.md` → `build_uboot_env.md`** — 對齊 `generate_uboot_bootable_script_image.md` 文件結構，加入 Docker 步驟、命名規範、通用輸出模板。
  重命名並重構 `01_BSP/04_U-Boot/Document/uboot_env.md`。

- **新增 `generate_uboot_bootable_script_image.md`** — 使用 `msi_generate_bootable_script_image.sh` 產生 bootable script image 的完整操作文件。
  建立 `01_BSP/04_U-Boot/Document/generate_uboot_bootable_script_image.md`。

- **改善 `build_uboot.md`** — 新增 Docker 截圖，步驟 9 加上 `msi_build.sh` 超連結。
  更新 `01_BSP/04_U-Boot/Document/build_uboot.md`。

</details>

### Problems encountered / How I solved them
- **`build_info.txt` appeared in script scan**: `msi_generate_bootable_script_image.sh` initially listed `build_info.txt` as a selectable option. Fixed by adding `! -name "build_info.txt"` to the `find` command.

<details>
<summary>中文</summary>

- **`build_info.txt` 出現在腳本選單中**：`find` 掃描所有 `.txt` 導致 `build_info.txt` 被列入選項。解法：在 `find` 指令加上 `! -name "build_info.txt"` 排除。

</details>

### What to do tomorrow
- .

---

## 2026-06-02

### What I did today

- **Add `msi_build_env.sh` — automated U-Boot environment binary build script** — replaces manual `mkenvimage` command steps with an interactive script that auto-scans available env `.txt` files, lets the user select one, compiles it with `mkenvimage`, outputs the `.env` to the same directory as the source, and writes a `build_info.txt` summary.
  Located in `01_BSP/04_U-Boot/U-Boot_Environment/msi_build_env.sh`; uses `mapfile -t` to collect txt files, numbered selection prompt, `mkenvimage -s 0x10000`, and generates `build_info.txt` with Source/Output/MD5/Build Date fields.

- **Organize U-Boot environment source files into versioned subdirectories** — established the directory structure `U-Boot_Environment/<profile>/<version>/` with `.txt` source files so each env profile is versioned and self-contained.
  Added `msi-ms5t09/v20260204/uboot-env-msi-5t09-v20260204.txt` and `msi-ms5t09-sdcard-burnin/v20260514/uboot-env-msi-5t09-sdcard-burnin-v20260514.txt`.

- **Rewrite `uboot_env.md` — document new env build workflow** — replaced the old manual `mkenvimage` steps with the new `msi_build_env.sh` workflow; added Docker setup steps (1-4), directory tree, output file table, and `build_info.txt` example.
  Updated `01_BSP/04_U-Boot/Document/uboot_env.md`; Docker photos (`verify_docker_image.png`, `start_docker.png`) copied from Buildroot Document/Photos.

- **Update `build_uboot.md` — add first-time note and output file table** — annotated step 8 (make defconfig) as first-build-only, and added a table showing output files with their paths and descriptions after the build completes.
  Updated `01_BSP/04_U-Boot/Document/build_uboot.md`.

- **Add comment to `CONFIG_HUSH_PARSER=y` in `msi_ms5t09_kl730_defconfig`** — documents why the hush shell parser is enabled: it causes `echo "text"` to strip double-quotes, enabling cleaner print log formatting.
  Added `# [MSI Alan]` comment block in `01_BSP/04_U-Boot/U-Boot/configs/msi_ms5t09_kl730_defconfig`.

<details>
<summary>中文</summary>

- **新增 `msi_build_env.sh` — 自動化 U-Boot 環境變數二進位建置腳本** — 取代原本的手動 `mkenvimage` 指令流程，改為互動式腳本：自動掃描可用的 env `.txt` 檔、讓使用者選擇、以 `mkenvimage` 編譯並輸出 `.env` 至與來源同目錄，並寫入 `build_info.txt` 摘要。
  建立於 `01_BSP/04_U-Boot/U-Boot_Environment/msi_build_env.sh`；使用 `mapfile -t` 收集 txt 檔、編號選單、`mkenvimage -s 0x10000`，並產生包含 Source/Output/MD5/Build Date 的 `build_info.txt`。

- **將 U-Boot 環境來源檔整理至版本化子目錄** — 建立 `U-Boot_Environment/<profile>/<version>/` 目錄結構，讓每個 env profile 有獨立版本資料夾。
  新增 `msi-ms5t09/v20260204/uboot-env-msi-5t09-v20260204.txt` 與 `msi-ms5t09-sdcard-burnin/v20260514/uboot-env-msi-5t09-sdcard-burnin-v20260514.txt`。

- **改寫 `uboot_env.md` — 記錄新的 env 建置流程** — 以 `msi_build_env.sh` 工作流程取代舊的手動 `mkenvimage` 步驟；新增 Docker 環境設定步驟（1-4）、目錄樹、輸出檔案表格與 `build_info.txt` 範例。
  更新 `01_BSP/04_U-Boot/Document/uboot_env.md`；Docker 照片（`verify_docker_image.png`、`start_docker.png`）從 Buildroot Document/Photos 複製過來。

- **更新 `build_uboot.md` — 新增首次備註與輸出檔案表格** — 在步驟 8（make defconfig）標注「僅首次 build 需要」，並在 build 完成後新增輸出檔案表格（含路徑與說明）。
  更新 `01_BSP/04_U-Boot/Document/build_uboot.md`。

- **在 `msi_ms5t09_kl730_defconfig` 的 `CONFIG_HUSH_PARSER=y` 加上註解** — 說明啟用 hush shell parser 的原因：使 `echo "text"` 去除雙引號，讓 print log 排版更整齊。
  在 `01_BSP/04_U-Boot/U-Boot/configs/msi_ms5t09_kl730_defconfig` 加上 `# [MSI Alan]` 註解區塊。

</details>

### Problems encountered / How I solved them
- **`msi_build_env.sh` output location**: Initial script output the `.env` to the root of `U-Boot_Environment/`; iterated through three revisions to correctly output to the same directory as the source `.txt` file using `$(dirname "$selected_txt")`.

<details>
<summary>中文</summary>

- **`msi_build_env.sh` 輸出路徑問題**：初版腳本將 `.env` 輸出至 `U-Boot_Environment/` 根目錄；經過三次修改，最終使用 `$(dirname "$selected_txt")` 正確輸出至與來源 `.txt` 相同的目錄。

</details>

### What to do tomorrow
- .

---