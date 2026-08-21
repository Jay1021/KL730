# 🔰 Building DTBs

The Device Tree source files are located in `01_BSP/05_Kernel/Kernel/arch/arm64/boot/dts/vtx/`.  
Please refer to the following procedure for building device tree blobs (`.dtb`).

We will use the existing docker container to build the DTBs.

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
   <img width="100%" src="./Photos/enter%20toolchain%20folder.png">


6. Set environment variables.
   ```shell
   source devel_leipzig
   ```
   <img width="100%" src="./Photos/set%20environment%20variables.png">

&nbsp;

Starting build DTBs.

7. Enter the `Kernel` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/05_Kernel/Kernel
   ```
   <img width="100%" src="./Photos/enter_kernel_folder.png">


8. *(Optional)* Set the DTB version.

   Edit `dtb_version.mk` to set the version string for each DTB.  
   The version will be written into the `model` field of the corresponding `.dtsi` file before building.

   ```makefile
   # dtb_version.mk
   DTB_VERSION_leipzig_msi_5t09 = msi-v1.0
   ```

   > The key format is `DTB_VERSION_<name>`, where `<name>` is the DTB filename without `.dtb`, with dashes replaced by underscores.  
   > e.g. `leipzig-msi-5t09.dtb` → `DTB_VERSION_leipzig_msi_5t09`


9. Run the build script.
   ```shell
   ./msi_dtbs_build.sh
   ```

   The script will display a menu to select which DTB(s) to build.

   ```
   ╔══════════════════════════════════════════════╗
   ║             MSI KL730 DTB Build              ║
   ╚══════════════════════════════════════════════╝

   =========================================
    Select DTB to build:
   =========================================
     0) All
     1) leipzig-fpga.dtb
     2) leipzig.dtb
     3) leipzig-klink.dtb
     4) leipzig-evm-it66121.dtb
     5) leipzig-evm-multi-sensor.dtb
     6) leipzig-hdk-3ch.dtb
     7) leipzig-hdk-2ch.dtb
     8) leipzig-hdk-kneo-pi.dtb
     9) leipzig-msi-5t09.dtb
   =========================================
   Enter number [0]:
   ```

   Enter `0` to build all DTBs, or a specific number to build a single DTB.


10. Build finish. After the build completes, a summary is printed.

    <img width="100%" src="./Photos/dtbs_compile_finish.png">

    The following files will be generated.

    | File | Path | Description |
    |------|------|-------------|
    | `*.dtb` | `output/*.dtb` | Device tree blobs |
    | `dtb_build_info.txt` | `output/dtb_build_info.txt` | Build summary (version, MD5, date) |

    `dtb_build_info.txt` example:
    ```
    Build Date    : 2026-06-01 10:30:00

    DTB           : leipzig-msi-5t09.dtb
    Version       : msi-v1.0
    MD5           : a1b2c3d4e5f67890abcdef1234567890

    DTB           : leipzig-hdk-3ch.dtb
    Version       : -
    MD5           : 1234567890abcdefa1b2c3d4e5f67890
    ```

    > `Version` shows the value from `dtb_version.mk`. If no version is configured for a DTB, it displays `-`.


11. Output folder structure.

    ```
    Kernel/
    └── output/
        ├── leipzig.dtb
        ├── leipzig-fpga.dtb
        ├── leipzig-klink.dtb
        ├── leipzig-evm-it66121.dtb
        ├── leipzig-evm-multi-sensor.dtb
        ├── leipzig-hdk-2ch.dtb
        ├── leipzig-hdk-3ch.dtb
        ├── leipzig-hdk-kneo-pi.dtb
        ├── leipzig-msi-5t09.dtb
        ├── leipzig-msi-5t09-msi-v1.0.dtb
        └── dtb_build_info.txt
    ```

    > If a version is configured in `dtb_version.mk` for a DTB, an additional copy with a version suffix (e.g., `leipzig-msi-5t09-msi-v1.0.dtb`) is also generated.

    > If only a single DTB was selected, only that `.dtb` (and its versioned copy if applicable) and `dtb_build_info.txt` will appear in `output/`.