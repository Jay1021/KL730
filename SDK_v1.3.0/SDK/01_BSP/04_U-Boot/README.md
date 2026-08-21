![banner](../../Photos/u-boot%20banner.png)


<!------------------------------------------------>
<!-------            🚀 Release            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🚀 Release</div>

## 📋 Version Matrix

### ⚙️ U-Boot

|    NAME    |    Date    |  Version  |  Image  | Notes                                           |
|:----------:|:----------:|:---------:|:-------:|-------------------------------------------------|
| MSI U-Boot | 2026/06/02 | `2021.10-msi-v1.0-20260602` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot/2021.10-msi-v1.0-20260601/signed_u-boot.bin) | Add `CONFIG_HUSH_PARSER=y` to strip quotes in echo output |

&nbsp;


### 📝 U-Boot Environment

#### MSI 5T09

|   NAME   |    Date    |   Version   |                                             Env                                             | Notes            |
|:--------:|:----------:|:-----------:|:-------------------------------------------------------------------------------------------:|------------------|
| MSI 5T09 | 2026/06/03 | `v20260204` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot_Environment/msi_ms5t09/v20260204/uboot_env_msi_5t09_v20260204.env) | Normal NAND boot |


#### MSI 5T09 SD Card Burn-in

|          NAME            |    Date    |   Version   |                                                                           Env                                                                            | Notes                                                                        |
|:------------------------:|:----------:|:-----------:|:--------------------------------------------------------------------------------------------------------------------------------------------------------:|------------------------------------------------------------------------------|
| MSI 5T09 SD Card Burn-in | 2026/06/04 | `v20260604` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot_Environment/msi_ms5t09_sdcard_burnin/v20260604/uboot_env_msi_5t09_sdcard_burnin_v20260604.env)  | Update `boot_sd` to load `msi_5t09_sdcard_burn_in_script.img` (standardized name) |
| MSI 5T09 SD Card Burn-in | 2026/06/03 | `v20260514` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot_Environment/msi_ms5t09_sdcard_burnin/v20260514/uboot_env_msi_5t09_sdcard_burnin_v20260514.env)  | Boot from SD card first for burn-in test; fallback to NAND                   |

&nbsp;


### 🖥️ U-Boot Bootable Script Image

#### MSI 5T09 SD Card Burn-in

|              NAME               |    Date    |   Version   |                                                                                 Image                                                                                  | Notes                                                                                     |
|:-------------------------------:|:----------:|:-----------:|:----------------------------------------------------------------------------------------------------------------------------------------------------------------------:|-------------------------------------------------------------------------------------------|
| MSI 5T09 SD Card Burn-In Script | 2026/06/04 | `v20260604` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot_Bootable_Script_Image/msi_5t09_sdcard_burn_in_script/v20260604/msi_5t09_sdcard_burn_in_script_v20260604.img)  | Update all flashed filenames to align with `pack_ms5t09_sdcard_burn_in.sh` output naming  |
| MSI 5T09 SD Card Burn-In Script | 2026/06/03 | `v20260603` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/U-Boot_Bootable_Script_Image/msi_5t09_sdcard_burn_in_script/v20260603/msi_5t09_sdcard_burn_in_script_v20260603.img)  | Auto-burn script image for SD card burn-in                                                |


&nbsp;


<!------------------------------------------------>
<!-------   ⚖️ Default Config Comparison   ------->
<!------------------------------------------------>
&emsp;
# <div align="center">⚖️ Default Config Comparison</div>

### ⚙️ U-Boot

| Item        | [`leipzig_defconfig`](./U-Boot/configs/leipzig_defconfig) | [`msi_ms5t09_kl730_defconfig`](./U-Boot/configs/msi_ms5t09_kl730_defconfig) |     Version      |
|-------------|:---------------------------------------------------------:|:---------------------------------------------------------------------------:|:----------------:|
| Hush Shell  |                      ❌                                    | `CONFIG_HUSH_PARSER=y` — `echo "text"` strips quotes (prints without `""`)  | `2021.10-msi-v1.0-20260602` |

&nbsp;


<!------------------------------------------------>
<!-------    ⚖️ Environment Comparison     ------->
<!------------------------------------------------>
&emsp;
# <div align="center">⚖️ Environment Comparison</div>

### 📝 U-Boot Environment

#### MSI 5T09

| Item         |  Variable  | [`uboot-env-msi-5t09-v20260204.txt`](./U-Boot_Environment/msi-ms5t09/v20260204/uboot-env-msi-5t09-v20260204.txt) |
|--------------|:----------:|------------------------------------------------------------------------------------------------------------------|
| IP Address   |  `ipaddr`  | `172.23.200.224`                                                                                                 |
| PHY Mode     | `phy_mode` | `rgmii-rxid`                                                                                                     |
| Boot Args    | `setargs`  | `setenv bootargs root=${root} mem=${mem} console=0,${baudrate} phy_mode=${phy_mode} earlycon quiet`              |

#### MSI 5T09 SD Card Burn-in

| Item           |  Variable   | [`uboot_env_msi_5t09_sdcard_burnin_v20260604.txt`](./U-Boot_Environment/msi_ms5t09_sdcard_burnin/v20260604/uboot_env_msi_5t09_sdcard_burnin_v20260604.txt) |
|----------------|:-----------:|------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Boot Command   |  `bootcmd`  | `run boot_sd; run boot_nand`                                                                                                                               |
| NAND Boot      | `boot_nand` | `run setargs; mtd read kernel_a 0x80000; mtd read dtb_a 0x2a00000; booti 0x80000 - 0x2a00000`                                                              |
| SD Boot        |  `boot_sd`  | `mmc rescan; mw.l 0xa00000 0x0 1; fatload mmc 0:0 0xa00000 msi_5t09_sdcard_burn_in_script.img; source 0xa00000`                                            |

&nbsp;


<!------------------------------------------------>
<!-------           📄 Document            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">📄 Document</div>

| Title                                    | Description                                                   |                Link                 |
|------------------------------------------|---------------------------------------------------------------|:-----------------------------------:|
| 🔰 Build U-Boot                          | How to build and sign U-Boot using Docker                              | [📄](./Document/build_uboot.md)                          |
| 🔰 Build U-Boot Environment              | Environment variables reference and how to generate env image          | [📄](./Document/build_uboot_env.md)                      |
| 🔰 Generate U-Boot Bootable Script Image | How to generate a U-Boot bootable script image using Docker            | [📄](./Document/generate_uboot_bootable_script_image.md) |