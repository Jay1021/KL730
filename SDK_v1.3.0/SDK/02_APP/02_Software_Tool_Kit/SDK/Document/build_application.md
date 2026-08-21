# 🔰 Build Application

We will use the existing docker container to build the application.  
Before starting, import the docker image if not yet done.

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
   <img width="100%" src="./Photos/enter_toolchain_folder.png">

6. Set environment variables.
   ```shell
   source devel_leipzig
   ```
   <img width="100%" src="./Photos/set_environment_variables.png">

&nbsp;

Starting to build the application.

7. Enter `vmf_nnm` folder.
   ```shell
   cd /SDK/SDK-v1.3.0/SDK/02_APP/02_Software_Tool_Kit/SDK/sdk/apps/vmf_nnm
   ```
   <img width="100%" src="./Photos/enter_apps_folder.png">
  

8. Build the application.
   ```shell
   ./msi_apps_build.sh
   ```
   <img width="100%" src="./Photos/msi_apps_build.png">
  

9. Select the build type when prompted.

   | Option | Build Type | Description |
   |--------|------------|-------------|
   | `1` | Release | O3, strip, NDEBUG, production (default) |
   | `2` | Alpha | O0, g3, ASAN, DEBUG, internal test |
   | `3` | Beta | O0, g3, ASAN, DEBUG, external test |
   <img width="100%" src="./Photos/select_build_type.png">


10. Select the build target when prompted.  
    Enter `0` to build all targets, or enter the corresponding number to build a specific target.  
    <img width="100%" src="./Photos/select_app_to_build.png">


11. Build complete. The output binaries will be generated in the `bin/kp_firmware/bin/` folder.
   ```
   vmf_nnm/
      └── bin/
           └── kp_firmware/
                    └── bin/
                         ├── msi_e_mirror
                         ├── msi_record
                         └── ...
   ```
   <img width="100%" src="./Photos/build_complete.png">