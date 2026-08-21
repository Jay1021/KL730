# 📦 MS5T09 SDCard Burn-In Packaging

`pack_ms5t09_sdcard_burn_in.sh` is a packaging script for the MS5T09 SD Card Burn-In procedure.  
It automatically reads the latest release versions from each BSP module's README, downloads all required binaries from the FTP server, and packs them into a single `.7z` archive ready for SD card flashing.

&nbsp;

## Prerequisites

The following tools must be installed on your host machine before running the script.

| Tool   | Install Command                                    |
|--------|----------------------------------------------------|
| `curl` | `sudo apt update && sudo apt install -y curl`      |
| `7z`   | `sudo apt update && sudo apt install -y p7zip-full` |

&nbsp;

## Steps

1. Open a terminal and navigate to the script directory.
   ```shell
   cd {YOUR_SDK_DIR_PATH}/SDK-v1.3.0/SDK/MSI_Tools/MS5T09_SDCard_Burn_In/
   ```

   <details>
   <summary>Example</summary>

   ```shell
   cd /SDK/SDK-v1.3.0/SDK/MSI_Tools/MS5T09_SDCard_Burn_In
   ```
   <img width="100%" src="./Photos/cd_ms5t09_sdcard_burnin.png">
   </details>

&nbsp;

2. Run the script [`pack_ms5t09_sdcard_burn_in.sh`](../Tools/MS5T09_SDCard_Burn_In/pack_ms5t09_sdcard_burn_in.sh).
   ```shell
   ./pack_ms5t09_sdcard_burn_in.sh
   ```

   The script will display the following title when it starts.  
   
   <img width="100%" src="./Photos/pack_ms5t09_sdcard_burnin_title.png">

&nbsp;


3. The script runs 16 steps automatically. Progress is shown for each step.

   > **Note:** If the output directory already exists (from a previous run), the script will prompt you to confirm deletion before proceeding.
   > ```
   >       WARNING: Output directory already exists: .../v1.7.2-beta-20260604
   >       Delete and recreate? [y/N]
   > ```
   > Enter `y` to delete the existing directory and start fresh, or `N` to abort.

   <img width="100%" src="./Photos/pack_ms5t09_sdcard_burnin_run_step.png">

&nbsp;


4. After all downloads complete, the script packs the output directory into a `.7z` archive and calculates its MD5 checksum.

   <img width="100%" src="./Photos/pack_ms5t09_sdcard_burnin_7z.png">

&nbsp;


5. The script prints a summary when all steps are complete.

   <img width="100%" src="./Photos/pack_ms5t09_sdcard_burnin_summary.png">

&nbsp;


## Output

### Output Directory

The script creates an output directory named `<version>-<YYYYMMDD>` inside the script's own directory.

```
MS5T09_SDCard_Burn_In/
└── v1.7.2-beta-20260604/   
   ├── v1.7.2-beta-20260604.7z
   ├── v1.7.2-beta-20260604.7z.md5
   └── v1.7.2-beta-20260604/
      ├── bl2.bin
      ├── bl31.bin   
      ├── signed_2k_blx.bin
      ├── bl33.bin
      ├── signed_u-boot.bin
      ├── uboot_env_msi_5t09.env
      ├── uboot.env
      ├── msi_5t09_sdcard_burn_in_script.img
      ├── Image
      ├── leipzig-msi-5t09.dtb
      ├── rootfs.squashfs
      ├── msi_e_mirror_ubifs.img
      └── version.txt
```

All files in the output directory are set to permission `777`.

&nbsp;

### Output Files

| File                                  | Renamed From                                        | Source README                          | Description                         |
|---------------------------------------|-----------------------------------------------------|----------------------------------------|-------------------------------------|
| `bl2.bin`                             | `signed_2k_bl2_dq_swap_1_standard.bin`              | `01_BSP/03_TF-A/README.md`             | TF-A BL2 bootloader                 |
| `bl31.bin`                            | `signed_bl31.bin`                                   | `01_BSP/03_TF-A/README.md`             | TF-A BL31 runtime firmware          |
| `signed_2k_blx.bin`                   | `signed_2k_blx_dq_swap_1_standard.bin`              | `01_BSP/03_TF-A/README.md`             | TF-A BLX bootloader                 |
| `bl33.bin`                            | `signed_u-boot.bin`                                 | `01_BSP/04_U-Boot/README.md`           | U-Boot binary (alias for BL33)      |
| `signed_u-boot.bin`                   | `signed_u-boot.bin`                                 | `01_BSP/04_U-Boot/README.md`           | U-Boot binary (signed copy)         |
| `uboot_env_msi_5t09.env`              | `uboot_env_msi_5t09_v<ver>.env`                     | `01_BSP/04_U-Boot/README.md`           | U-Boot environment (MSI 5T09)       |
| `uboot.env`                           | `uboot_env_msi_5t09_sdcard_burnin_v<ver>.env`       | `01_BSP/04_U-Boot/README.md`           | U-Boot environment (SD Card Burn-in) |
| `msi_5t09_sdcard_burn_in_script.img`  | `msi_5t09_sdcard_burn_in_script_v<ver>.img`         | `01_BSP/04_U-Boot/README.md`           | U-Boot bootable script image        |
| `Image`                               | `Image`                                             | `01_BSP/05_Kernel/README.md`           | Linux kernel image                  |
| `leipzig-msi-5t09.dtb`                | `leipzig-msi-5t09.dtb`                              | `01_BSP/05_Kernel/README.md`           | Device tree binary (MSI 5T09)       |
| `rootfs.squashfs`                     | `rootfs.squashfs`                                   | `01_BSP/02_Buildroot/README.md`        | Root filesystem image               |
| `msi_e_mirror_ubifs.img`              | `msi_e_mirror_ubifs.img`                            | `02_APP/02_Software_Tool_Kit/SDK/README.md` | MSI E Mirror application UBIFS  |
| `version.txt`                         | —                                                   | —                                      | Version record for all packaged files |

&nbsp;

### Archive & MD5

After packing, two additional files are created alongside the output directory:

| File                              | Description                                          |
|-----------------------------------|------------------------------------------------------|
| `<version>-<YYYYMMDD>.7z`         | All output files packed flat (no subfolder inside the archive) |
| `<version>-<YYYYMMDD>.7z.md5`     | MD5 checksum of the `.7z` archive (hash string only) |

Both files are set to permission `777`.

&nbsp;

### `version.txt`

`version.txt` is generated inside the output directory and records the source filename and version of every downloaded file.

**Example:**
```
# MS5T09 SDCard Burn-In - v1.7.2-beta - 20260604
# Generated by pack_ms5t09_sdcard_burn_in.sh

[BL2]
  File    : bl2.bin
  Source  : signed_2k_bl2_dq_swap_1_standard.bin
  Version : pre-built

[BL31]
  File    : bl31.bin
  Source  : signed_bl31.bin
  Version : pre-built

[BLX]
  File    : signed_2k_blx.bin
  Source  : signed_2k_blx_dq_swap_1_standard.bin
  Version : pre-built

[U-Boot]
  File    : bl33.bin, signed_u-boot.bin
  Source  : signed_u-boot.bin
  Version : 2021.10-msi-v1.0-20260602

[U-Boot Env - MSI 5T09]
  File    : uboot_env_msi_5t09.env
  Source  : uboot_env_msi_5t09_v20260204.env
  Version : v20260204

[U-Boot Env - MSI 5T09 SD Card Burn-in]
  File    : uboot.env
  Source  : uboot_env_msi_5t09_sdcard_burnin_v20260514.env
  Version : v20260514

[U-Boot Bootable Script Image]
  File    : msi_5t09_sdcard_burn_in_script.img
  Source  : msi_5t09_sdcard_burn_in_script_v20260603.img
  Version : v20260603

[Kernel]
  File    : Image
  Source  : Image
  Version : 6.1.0-msi-v1.0-20260528

[DTB]
  File    : leipzig-msi-5t09.dtb
  Source  : leipzig-msi-5t09.dtb
  Version : msi-v1.0-20260528

[Rootfs]
  File    : rootfs.squashfs
  Source  : rootfs.squashfs
  Version : msi-v1.1-20260602

[UBIFS]
  File    : msi_e_mirror_ubifs.img
  Source  : msi_e_mirror_ubifs.img
  Version : v1.7.2-beta
```

&nbsp;


## How It Works

Each download step uses `awk` to locate the corresponding section heading in the BSP README, then `grep -oP` to extract the first `[🔗](url)` FTP link. The URL, source filename, and version are passed to `curl` and appended to `version.txt`.

&nbsp;

- **Step 1** — Read version from `02_APP/.../SDK/README.md` (first `v*` table row, column 2); used as output dir name
- **Step 2** — Create output dir `<version>-<YYYYMMDD>/`; prompts before deleting if it already exists
- **Step 3** — Download BL2 from `01_BSP/03_TF-A/README.md` § `### ⚡ BL2` → `bl2.bin`
- **Step 4** — Download BL31 from `01_BSP/03_TF-A/README.md` § `### 🛡️ BL31` → `bl31.bin`
- **Step 5** — Download BLX from `01_BSP/03_TF-A/README.md` § `### 🧩 BLX` → `signed_2k_blx.bin`
- **Step 6** — Download U-Boot from `01_BSP/04_U-Boot/README.md` § `### ⚙️ U-Boot` → saved as both `bl33.bin` and `signed_u-boot.bin` (one download + `cp`)
- **Step 7** — Download U-Boot Env (MSI 5T09) from `01_BSP/04_U-Boot/README.md` § `#### MSI 5T09$` → `uboot_env_msi_5t09.env` (`$` anchors exact heading)
- **Step 8** — Download U-Boot Env (SD Card Burn-in) from `01_BSP/04_U-Boot/README.md` § `#### MSI 5T09 SD Card Burn-in` → `uboot.env`
- **Step 9** — Download Bootable Script Image from `01_BSP/04_U-Boot/README.md` § `### 🖥️ U-Boot Bootable Script Image` → `msi_5t09_sdcard_burn_in_script.img`
- **Step 10** — Download Kernel from `01_BSP/05_Kernel/README.md` § `### 🐧 Kernel` → `Image`
- **Step 11** — Download DTB from `01_BSP/05_Kernel/README.md` § `### 🌲 DTB` → `leipzig-msi-5t09.dtb`
- **Step 12** — Download rootfs from `01_BSP/02_Buildroot/README.md` § `## 📋 Version Matrix` → `rootfs.squashfs`
- **Step 13** — Download UBIFS from `02_APP/.../SDK/README.md` (FTP link from column 8 of first `v*` row) → `msi_e_mirror_ubifs.img`
- **Step 14** — `chmod -R 777` on output directory
- **Step 15** — Pack all files **flat** (no subfolder) into `<version>-<YYYYMMDD>.7z`
- **Step 16** — Write MD5 hash string to `<version>-<YYYYMMDD>.7z.md5`