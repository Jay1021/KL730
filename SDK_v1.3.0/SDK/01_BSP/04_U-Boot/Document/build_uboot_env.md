# 🔰 U-Boot Environment

## Variables

| Variable | Description | Example |
|----------|-------------|---------|
| `bootcmd` | Command executed automatically after countdown expires | `run setargs;mtd read kernel_a 0x80000;mtd read dtb_a 0x2a00000;booti 0x80000 - 0x2a00000` |
| `setargs` | Sets boot arguments into `bootargs` variable (root fs, memory, console, etc.) | `setenv bootargs;setenv bootargs root=${root} mem=${mem} console=0,${baudrate} phy_mode=${phy_mode} ${mtdparts} earlycon` |
| `bootdelay` | Seconds U-Boot waits before executing `bootcmd`. Set `0` for instant boot, `-1` to disable autoboot. | `0` |
| `baudrate` | Console baud rate (bps). Default is `115200` if not set. | `115200` |
| `ethact` | Active Ethernet device used for network operations. | `ethernet@c4000000` / `ax88179_eth` |
| `ethaddr` | Ethernet MAC address for eth0. | `02:00:01:00:01:86` |
| `ipaddr` | IP address of the board; required for `tftp`. | `172.23.1.134` |
| `serverip` | IP address of the TFTP server; required for `tftp`. | `172.17.0.12` |
| `gatewayip` | IP address of the gateway (router); required for `tftp`. | `172.23.0.1` |
| `netmask` | Subnet mask of the board; required for `tftp`. | `255.255.0.0` |
| `phy_mode` | Ethernet PHY operation mode. Supported: `rmii`, `rgmii`, `mii`. | `rmii` |
| `mem` | Limits memory covered by the linear mapping. | `1024M` |
| `mtdparts` | Flash partition layout. Partition names must end with `_a` for USB Fastboot. | `mtdparts=spi_nand:512K@0x00000000(blx_a),1024K@0x240000(u-boot_a),...` |

&nbsp;

## Make U-Boot Environment File

`mkenvimage` is a U-Boot tool that converts environment variable text files into a binary image (`.env`).  
This allows pre-defined environment variables to be flashed directly to the device.

We will use the existing docker container to run `msi_build_env.sh`.

1. Copy the docker image from FTP to your PC.

   | Filename                                  | FTP Path                                                                              |
   |-------------------------------------------|---------------------------------------------------------------------------------------|
   | `build-kl730-sdk-ubuntu20.04_latest.tar`  | ftp://172.16.113.59/funtoro/NAS/MS5T09/Docker/build-kl730-sdk-ubuntu20.04_latest.tar  |


2. Import the docker image.
   ```shell
   docker load -i {YOUR_LOCAL_PATH}/build-kl730-sdk-ubuntu20.04_latest.tar
   ```

   <details>
      <summary>Example</summary>

      ```shell
      docker load -i ~/Downloads/build-kl730-sdk-ubuntu20.04_latest.tar
      ```
   </details>


3. Verify the image was imported successfully.
   ```shell
   docker images | grep build-kl730-sdk-ubuntu20.04
   ```
   <img width="100%" src="./Photos/verify_docker_image.png">

&nbsp;

Now start the docker container.

4. Start `build-kl730-sdk-ubuntu20.04` docker.
   ```shell
   docker run -it -v {YOUR_SDK_DIR_PATH}:/SDK --name {DOCKER_NAME} build-kl730-sdk-ubuntu20.04
   ```

   <details>
      <summary>Example</summary>

      ```shell
      docker run -it -v ~/MSI_ACS/Kneron/KL730/SDK/20250619_KL730_Release_v1.3.0:/SDK --name build-kl730-sdk-1.3.0-ubuntu20.04 build-kl730-sdk-ubuntu20.04
      ```
      <img width="100%" src="./Photos/start_docker.png">
   </details>

   &nbsp;

   If the docker container is already running, enter it directly.
   ```shell
   docker exec -it {DOCKER_NAME} /bin/bash
   ```

   <details>
      <summary>Example</summary>

      ```shell
      docker exec -it build-kl730-sdk-1.3.0-ubuntu20.04 /bin/bash
      ```
   </details>

&nbsp;

Prepare the U-Boot environment `.txt` file.

5. Place the env file in a versioned subdirectory under `U-Boot_Environment/`, following this naming convention:

   ```
   U-Boot_Environment/
   └── <profile_name>/
       └── <version>/
           └── uboot_env_<profile_name>_<version>.txt
   ```

   > **Note:** The filename **must** start with `uboot_env_` — the build script only scans for files matching `uboot_env_*.txt`.

   <details>
   <summary>Example</summary>

   ```
   U-Boot_Environment/
   ├── msi_ms5t09/
   │   └── v20260204/
   │       ├── uboot_env_msi_5t09_v20260204.txt   ← edit this to update env vars
   │       ├── uboot_env_msi_5t09_v20260204.env   ← generated output
   │       └── build_info.txt                     ← build summary (MD5, date)
   ├── msi_ms5t09_sdcard_burnin/
   │   └── v20260514/
   │       ├── uboot_env_msi_5t09_sdcard_burnin_v20260514.txt
   │       ├── uboot_env_msi_5t09_sdcard_burnin_v20260514.env
   │       └── build_info.txt
   └── msi_build_env.sh                                        ← build script
   ```
   </details>

   > **Note:** `mkenvimage` is built as part of U-Boot. Run `./msi_build.sh` inside `U-Boot/` first if the tool does not exist yet.

&nbsp;

Starting to generate the env image.

6. Enter `U-Boot_Environment` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/04_U-Boot/U-Boot_Environment/
   ```
   <img width="100%" src="./Photos/cd_uboot_environment.png">


7. Run the build script [`msi_build_env.sh`](../U-Boot_Environment/msi_build_env.sh).
   ```shell
   ./msi_build_env.sh
   ```

   The script will scan for available `.txt` files and prompt you to select one.

   <img width="100%" src="./Photos/msi_build_env.png">


8. Build finish. After the build completes, a summary is printed.

   ```
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
      U-Boot Env Build Summary
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
     Source        : <source>
     Output        : <output>
     Size          : <size>
     MD5           : <md5>
     Build Date    : <date>
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   ```

   <img width="100%" src="./Photos/u-boot_env_compile_finish.png">


9. The generated `.env` and `build_info.txt` will be placed in the same folder as the selected `.txt` file.

   ```
   U-Boot_Environment/
   └── <profile_name>/
       └── <version>/
           ├── uboot_env_<profile_name>_<version>.txt
           ├── uboot_env_<profile_name>_<version>.env   ← compiled env binary
           └── build_info.txt                           ← build summary
   ```

   | File                                | Path                            | Description                        |
   |-------------------------------------|---------------------------------|------------------------------------|
   | `uboot_env_<profile>_<version>.env` | same directory as source `.txt` | Compiled U-Boot environment binary |
   | `build_info.txt`                    | same directory as source `.txt` | Build summary (MD5, date)          |

   **`build_info.txt`:**
   ```
   Source        : <source>
   Output        : <output>
   MD5           : <md5>
   Build Date    : <date>
   ```


&nbsp;

## Quick Reference

Override `setargs` at runtime:
```shell
setenv setargs 'setenv bootargs root=${root} mem=${mem} console=0,${baudrate} phy_mode=${phy_mode} quiet'
```


Override MAC address at runtime:
```shell
setenv -f ethaddr E2:E7:0E:D6:39:B3
```

> Random MAC address generator: https://miniwebtool.com/mac-address-generator/
