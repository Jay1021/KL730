# 🔰 Generate U-Boot Bootable Script Image

We will use the existing docker container to generate the bootable script image.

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

Prepare the U-Boot script `.txt` file.

5. Place the script in a versioned subdirectory under `U-Boot_Bootable_Script/`, following this naming convention:

   ```
   U-Boot_Bootable_Script/
   └── <script_name>/
       └── <version>/
           └── <script_name>.txt
   ```

   <details>
   <summary>Example</summary>

   ```
   U-Boot_Bootable_Script/
   └── msi_5t09_sdcard_burn_in_script/
       └── v20260603/
           └── msi_5t09_sdcard_burn_in_script_v20260603.txt
   ```
   </details>

   An example script is already provided at [`msi_5t09_sdcard_burn_in_script_v20260603.txt`](../U-Boot_Bootable_Script/msi_5t09_sdcard_burn_in_script/v20260603/msi_5t09_sdcard_burn_in_script_v20260603.txt). You can use it as a reference or create your own.

&nbsp;

Starting to generate the bootable image.

6. Enter `U-Boot_Bootable_Script/` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/01_BSP/04_U-Boot/U-Boot_Bootable_Script/
   ```
   <img width="100%" src="./Photos/cd_uboot_bootable_script.png">  


7. Run the build script [`msi_generate_bootable_script_image.sh`](../U-Boot_Bootable_Script/msi_generate_bootable_script_image.sh).
   ```shell
   ./msi_generate_bootable_script_image.sh
   ```

   The script will scan for available `.txt` files and prompt you to select one.

   <img width="100%" src="./Photos/msi_generate_bootable_script_image.png">  


8. Build finish. After the build completes, a summary is printed.

   ```
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
      U-Boot Bootable Script Image Summary
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
     Source        : <source>
     Output        : <output>
     Size          : <size>
     MD5           : <md5>
     Build Date    : <date>
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   ```

   <img width="100%" src="./Photos/bootable_script_image_build_finish.png">  


9. The generated `.img` and `build_info.txt` will be placed in the same folder as the selected `.txt` file.

   ```
   U-Boot_Bootable_Script/
   └── <script_name>/
       └── <version>/
           ├── <script_name>_<version>.txt
           ├── <script_name>_<version>.img   ← bootable image
           └── build_info.txt                ← build summary
   ```

   | File                          | Path                            | Description                           |
   |-------------------------------|---------------------------------|---------------------------------------|
   | `<script_name>_<version>.img` | same directory as source `.txt` | Compiled U-Boot bootable script image |
   | `build_info.txt`              | same directory as source `.txt` | Build summary (MD5, date)             |

   **`build_info.txt`:**
   ```
   Source        : <source>
   Output        : <output>
   MD5           : <md5>
   Build Date    : <date>
   ```

&nbsp;