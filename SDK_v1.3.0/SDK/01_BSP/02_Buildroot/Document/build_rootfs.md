# 🔰 Building Root File System 

The Root File System source code is located in `01_BSP/02_Buildroot` folder.   
Please refer to the following procedure for building the rootfs file (`rootfs.squashfs`).  

We will use the existing docker container to build the `rootfs.squashfs`.  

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


Starting build `rootfs`.

7. Enter `Buildroot` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/02_Buildroot/Buildroot
   ```
   <img width="100%" src="./Photos/enter%20buildroot%20folder.png">

&nbsp;

> **Note:** Steps 8 and 9 are only required for the **first build** or after running `make clean`.  
> If you have already configured the build environment, skip directly to **Step 10**.

8. Clean the previous build output to ensure a fresh build environment.
   ```shell
   make clean
   ```
   <img width="100%" src="./Photos/make_clean.png">


9. Load the default configuration.
   ```shell
   make msi_ms5t09_kl730_defconfig
   ```
   <img width="100%" src="./Photos/load_msi_ms5t09_kl730_defconfig.png">


10. Run the build script.
    ```shell
    ./msi_build.sh
    ```
    > `msi_build.sh` runs `make target-post-image` internally, then copies a versioned image and prints a build summary.

    The script will display the following title when it starts.

    ```
    ╔══════════════════════════════════════════════╗
    ║          MSI KL730 Buildroot Build           ║
    ╚══════════════════════════════════════════════╝
    ```


11. Build finish. After the build completes, a summary is printed.
    <img width="100%" src="./Photos/compile_finish.png">

    | File                          | Path                                          | Description                                                 |
    |-------------------------------|-----------------------------------------------|-------------------------------------------------------------|
    | `rootfs.squashfs`             | `output/images/rootfs.squashfs`               | Original root filesystem image                              |
    | `rootfs-<version>.squashfs`   | `output/images/rootfs-<version>.squashfs`     | Versioned copy (e.g. `rootfs-msi-v1.0-2026.06.02.squashfs`) |
    | `build_info.txt`              | `output/images/build_info.txt`                | Build summary (version, MD5, date)                          |

    **`build_info.txt` example:**
    ```
    Name        : MSI Buildroot
    Version     : msi-v1.0-2026.05.27
    ID          : msi_buildroot
    Version ID  : msi-v1.0-2026.05.27
    Pretty Name : MSI Buildroot msi-v1.0-2026.05.27
    Build Date  : 2026-05-27 10:54:43

    Images      : rootfs.squashfs
    MD5         : 71c4e8aad0eefe62cb3ef2e48ef2b3b3

    Images      : rootfs-msi-v1.0-2026.05.27.squashfs
    MD5         : 71c4e8aad0eefe62cb3ef2e48ef2b3b3
    ```
