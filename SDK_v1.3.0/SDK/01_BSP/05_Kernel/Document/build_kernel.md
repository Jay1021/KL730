# 🔰 Building Kernel

The Kernel source code is located in `01_BSP/05_Kernel` folder.  
Please refer to the following procedure for building the kernel binary (`Image`) and device tree blob (`.dtb`).

We will use the existing docker container to build the `Kernel`.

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

Starting build `Kernel`.

7. Enter the `Kernel` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/05_Kernel/Kernel
   ```
   <img width="100%" src="./Photos/enter_kernel_folder.png">


8. Load default configuration.
   ```shell
   make leipzig_defconfig
   ```


9. *(Optional)* Customize the kernel configuration.
   ```shell
   make menuconfig
   ```


10. Run the build script.
    ```shell
    ./msi_build.sh
    ```

    The script will display the following title when it starts.

    ```
    ╔══════════════════════════════════════════════╗
    ║            MSI KL730 Kernel Build            ║
    ╚══════════════════════════════════════════════╝
    ```


11. Build finish. After the build completes, a summary is printed.
    <img width="100%" src="./Photos/compile_finish.png">

    The following files will be generated.
    
    | File                    | Path                           | Description                        |
    |-------------------------|--------------------------------|------------------------------------|
    | `Image`                 | `output/Image`                 | Kernel binary                      |
    | `Image-<version>`       | `output/Image-<version>`       | Kernel binary with version suffix  |
    | `kernel_build_info.txt` | `output/kernel_build_info.txt` | Build summary (version, MD5, date) |

    `kernel_build_info.txt` example:
    ```
    Version       : 6.1.0-msi-v1.0-20260528
    ABI Version   : 6.1.0
    Build Date    : 2026-06-01 10:30:00

    Images        : Image
    MD5           : a1b2c3d4e5f67890abcdef1234567890

    Images        : Image-6.1.0-msi-v1.0-20260528
    MD5           : a1b2c3d4e5f67890abcdef1234567890
    ```


12. After the kernel build, the script will prompt whether to continue building DTBs.

    ```
    Build DTBs now? [y/N]:
    ```

    - Enter `y` to launch `msi_dtbs_build.sh` immediately.
    - Enter `N` (or press Enter) to skip.

    > For detailed DTB build steps, refer to [build_dtbs.md](./build_dtbs.md).


13. Output folder structure.

    ```
    Kernel/
    └── output/
        ├── Image
        ├── Image-6.1.0-msi-v1.0-20260528
        └── kernel_build_info.txt
    ```

    If DTBs were also built, the following files will also be present.

    ```
    Kernel/
    └── output/
        ├── Image
        ├── Image-6.1.0-msi-v1.0-20260528
        ├── kernel_build_info.txt
        ├── leipzig.dtb
        ├── leipzig-fpga.dtb
        ├── leipzig-klink.dtb
        ├── leipzig-evm-it66121.dtb
        ├── leipzig-evm-multi-sensor.dtb
        ├── leipzig-hdk-2ch.dtb
        ├── leipzig-hdk-3ch.dtb
        ├── leipzig-hdk-kneo-pi.dtb
        ├── leipzig-msi-5t09.dtb
        └── dtb_build_info.txt
    ```

