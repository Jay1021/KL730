![banner](./Photos/kernel_banner.png)


<!------------------------------------------------>
<!-------            🚀 Release            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🚀 Release</div>

## 📋 Version Matrix

### 🐧 Kernel

|    NAME     |    Date    |          Version           |                                          Image                                           | Notes                                                                                                       |
|:-----------:|:----------:|:--------------------------:|:----------------------------------------------------------------------------------------:|-------------------------------------------------------------------------------------------------------------|
| MSI Kernel  | 2026/05/28 | `6.1.0-msi-v1.0-20260528`  | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/Kernel/6.1.0-msi-v1.0-20260528/Image)  | Screen Panel (sn65dsi84), IR Sensor, GPIO Keys, Light Sensor (ltrf216a), RTC (DS1337), MMC/SD               |


### 🌲 DTB

|       NAME       |    Date    |       Version        |                                              dtb                                               | Notes                                         |
|:----------------:|:----------:|:--------------------:|:----------------------------------------------------------------------------------------------:|-----------------------------------------------|
| leipzig-msi-5t09 | 2026/06/01 | `msi-v1.0-20260528`  | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/dtbs/msi-v1.0-20260528/leipzig-msi-5t09.dtb) | Initial DTB release for MSI 5T09 hardware     |

&nbsp;


<!------------------------------------------------>
<!-------      ⚖️ DTB Comparison           ------->
<!------------------------------------------------>
&emsp;
# <div align="center">⚖️ DTB Comparison</div>

| Feature        | Default [`leipzig.dtb`](./Kernel/arch/arm64/boot/dts/vtx/leipzig.dts) | MSI [`leipzig-msi-5t09.dtb`](./Kernel/arch/arm64/boot/dts/vtx/leipzig-msi-5t09.dts) |
|----------------|-----------------------------------------------------------------------|-------------------------------------------------------------------------------------|
| Screen Panel   | Standard                                                              | sn65dsi84 (MIPI→LVDS), 188 MHz clock, PWM backlight                                 |
| IR Sensor      | ❌                                                                     | gpio-ir-receiver on `GPIO1_25`                                                      |
| Key Button     | ❌                                                                     | 5× GPIO keys (`GPIO0` 0–4)                                                          |
| Light Sensor   | ❌                                                                     | ltrf216a on I2C1                                                                    |
| RTC            | SGC built-in                                                          | DS1337 on I2C2, SGC disabled                                                        |
| MMC / SD       | MMC0 (WP enabled)                                                     | MMC0 (WP disabled) + MMC1 (SD card)                                                 |

&nbsp;


<!------------------------------------------------>
<!-------           📄 Document            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">📄 Document</div>

| Title                  | Description                                            |                Link                |
|------------------------|--------------------------------------------------------|:----------------------------------:|
| 🔰 Build Kernel        | How to build the kernel using Docker                   | [📄](./Document/build_kernel.md)   |
| 🔰 Check Version       | How to check the kernel version on the target device   | [📄](./Document/check_version.md)  |
| 🔰 Change Version      | How to customize the kernel version suffix             | [📄](./Document/change_version.md) |
| 🔰 MSI E Mirror Modify | Kernel DTS modifications for MSI 5T09                  |   [📄](./MSI_E_MIRROR_MODIFY.md)   |