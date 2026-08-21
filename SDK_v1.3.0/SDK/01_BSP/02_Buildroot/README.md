![banner](./Photos/rootfs_banner.png)


<!------------------------------------------------>
<!-------            🚀 Release            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🚀 Release</div>

## 📋 Version Matrix

|     NAME      |    Date    |       Version       |                                          rootfs Image                                          | Notes                                                       |
|:-------------:|:----------:|:-------------------:|:----------------------------------------------------------------------------------------------:|-------------------------------------------------------------|
| MSI Buildroot | 2026/06/02 | `msi-v1.1-20260602` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/Buildroot/msi-v1.1-20260602/rootfs.squashfs) | Added U-Boot version reading (S00uboot-version)             |
| MSI Buildroot | 2026/05/27 | `msi-v1.0-20260527` | [🔗](ftp://172.16.113.59/funtoro/NAS/MS5T09/Image/Buildroot/msi-v1.0-20260527/rootfs.squashfs) | Added GDB, Root Password (`msiroot`), SSH Server (Dropbear) |

&nbsp;


<!------------------------------------------------>
<!-------   ⚖️ Default Config Comparison   ------->
<!------------------------------------------------>
&emsp;
# <div align="center">⚖️ Default Config Comparison</div>

| Item           | `leipzig_rootfs_defconfig` | `msi_ms5t09_kl730_defconfig`                       |
|----------------|----------------------------|----------------------------------------------------|
| GDB            | ❌                          | `BR2_PACKAGE_GDB=y`、`BR2_PACKAGE_GDB_DEBUGGER=y`   |
| Root Password  | ❌                          | `msiroot`                                          |
| SSH Server     | ❌                          | Dropbear (`BR2_PACKAGE_DROPBEAR`)                  |

&nbsp;


<!------------------------------------------------>
<!-------           📄 Document            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">📄 Document</div>

| Title                      | Description                                          |                Link                |
|----------------------------|------------------------------------------------------|:----------------------------------:|
| 🔰 Build Root File System  | How to build rootfs using Docker                     | [📄](./Document/build_rootfs.md)   |
| 🔰 Check Version           | How to check the OS version on the target device     | [📄](./Document/check_version.md)  |
| 🔰 Change Version          | How to customize the OS version in `/etc/os-release` | [📄](./Document/change_version.md) |
| 🔰 Check U-Boot Version    | How to check the U-Boot version on the target device | [📄](./Document/check_uboot_version.md) |

