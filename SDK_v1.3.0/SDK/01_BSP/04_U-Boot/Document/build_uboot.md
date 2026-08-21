# 🔰 Building U-Boot

The U-Boot source code is located in `01_BSP/04_U-Boot` folder.  
Please refer to the following procedure for building and signing the U-Boot image (`signed_u-boot.bin`).

We will use the existing docker container to build the `U-Boot`.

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
      docker run -it \
        -v ~/MSI_ACS/Kneron/KL730/SDK/20250619_KL730_Release_v1.3.0:/SDK \
        --name build-kl730-sdk-1.3.0-ubuntu20.04 \
        build-kl730-sdk-ubuntu20.04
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

Before compilation, users need to configure environment variables for the toolchain.

5. Enter `03_Toolchain` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/03_Toolchain/
   ```
   <img width="100%" src="../Photos/enter%20toolchain%20folder.png">


6. Set environment variables.
   ```shell
   source devel_leipzig
   ```
   <img width="100%" src="../Photos/set%20environment%20variables.png">

&nbsp;

Starting build `U-Boot`.

7. Enter `U-Boot` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/04_U-Boot/U-Boot/
   ```
   <img width="100%" src="../Photos/enter%20u-boot%20folder.png">


&nbsp;
> **Note:** Step 8 is only required for the **first build** or after running `make clean`.  
> If you have already configured the build environment, skip directly to **Step 9**.

8. Load the MSI default configuration.
   ```shell
   make msi_ms5t09_kl730_defconfig
   ```
   <img width="100%" src="./Photos/load_msi_ms5t09_kl730_defconfig.png">


9. Run the build script [`msi_build.sh`](../U-Boot/msi_build.sh).
    ```shell
    ./msi_build.sh
    ```

    The script will display the following title when it starts.

    ```
    ╔══════════════════════════════════════════════╗
    ║            MSI KL730 U-Boot Build            ║
    ╚══════════════════════════════════════════════╝
    ```


10. Build finish. After the build completes, a summary is printed.  
   
    <img width="100%" src="./Photos/compile_finish.png">

    | File                              | Path                                              | Description                                                          |
    |-----------------------------------|---------------------------------------------------|----------------------------------------------------------------------|
    | `u-boot.bin`                      | `output/u-boot.bin`                               | Original U-Boot binary                                               |
    | `u-boot-<version>.bin`            | `output/u-boot-<version>.bin`                     | Versioned copy (e.g. `u-boot-2021.10-msi-v1.0-20260601.bin`)        |
    | `signed_u-boot.bin`               | `output/signed_u-boot.bin`                        | Signed U-Boot binary (via SignTool)                                  |
    | `signed_u-boot-<version>.bin`     | `output/signed_u-boot-<version>.bin`              | Versioned signed copy (e.g. `signed_u-boot-2021.10-msi-v1.0-20260601.bin`) |
    | `uboot_build_info.txt`            | `output/uboot_build_info.txt`                     | Build summary (version, MD5, date)                                   |

    **`uboot_build_info.txt` example:**
    ```
    Version       : 2021.10-msi-v1.0-20260601
    Build Date    : 2026-06-01 10:00:00

    Images        : u-boot.bin
    MD5           : a1b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4

    Images        : u-boot-2021.10-msi-v1.0-20260601.bin
    MD5           : a1b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4

    Images        : signed_u-boot.bin
    MD5           : b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4e5

    Images        : signed_u-boot-2021.10-msi-v1.0-20260601.bin
    MD5           : b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4e5
    ```

