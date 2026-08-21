# Build TP2855 Driver

We will use the existing docker container to build the `Kernel`.

1. Start `build-kl730-sdk-ubuntu20.04` docker
   ```shell
   docker run -it -v {YOUR_SDK_DIR_PATH}:/SDK --name {DOCKER_NAEM} build-kl730-sdk-ubuntu20.04
   ```   

   <details>
      <summary>Example</summary>

      ```shell
      docker run -it -v ~/MSI_ACS/Kneron/KL730/SDK/20250619_KL730_Release_v1.3.0:/SDK -v /home/meimei/MSI_ACS/Kneron/KL730/nfs:/home/meimei/MSI_ACS/Kneron/KL730/nfs --name build-kl730-sdk-1.3.0-ubuntu20.04 build-kl730-sdk-ubuntu20.04  
      ```
   </details>
&nbsp;

Before compilation, users need to configure environment variables for the toolchain.  
Alternatively, users can execute the provided script in the Buildroot directory to configure environment variables as follows.

2. Enter `03_Toolchain` folder.
   ```shell
   cd /SDK/SDK/03_Toolchain/
   ```

3. Set environment variables.
   ```shell
   source devel_leipzig
   ```
&nbsp;

Download the required files to [Drivers](./Drivers) folder.

4. Download `Wrapper_1.4_Leipzig.tar.gz`  
   [(//172.16.113.59/funtoro/NAS/Kneron/KL730/Driver/Wrapper_1.4_Leipzig.tar.gz)](//172.16.113.59/funtoro/NAS/Kneron/KL730/Driver/Wrapper_1.4_Leipzig.tar.gz)
5. Download `tp2855_v1.0.0.2.tar.gz` to `./Drivers/TP2855/` folder  
   [(//172.16.113.59/funtoro/NAS/Kneron/KL730/Driver/TP2855/tp2855_v1.0.0.2.tar.gz)](//172.16.113.59/funtoro/NAS/Kneron/KL730/Driver/TP2855/tp2855_v1.0.0.2.tar.gz)

```shell
📂 SDK
 ┣ 📂 01_BSP
 ┣ 📂 02_APP
 ┣ 📂 03_Toolchain
 ┣ 📂 04_Firmware
 ┣ 📂 05_Tool
 ┣ 📂 Drivers
 ┃ ┣ 📂 TP2855
 ┃ ┃ ┗ 📦 tp2855_v1.0.0.2.tar.gz
 ┃ ┗ 📦 Wrapper_1.4_Leipzig.tar.gz
 ┣ 
```
<!-- 📂 📦 📜 -->

&nbsp;

Extract compressed file.

6. Extract `Wrapper_1.4_Leipzig.tar.gz`
   ```shell
   tar -zxf Wrapper_1.4_Leipzig.tar.gz
   ```
   
7. Extract `tp2855_v1.0.0.2.tar.gz` to `Wrapper_1.4_Leipzig/drivers/` folder
   ```shell
   tar -zxf TP2855/tp2855_v1.0.0.2.tar.gz -C Wrapper_1.4_Leipzig/drivers/
   ```

```shell
📂 SDK
 ┣ ...
 ┣ 📂 Drivers
 ┃ ┣ 📂 TP2855
 ┃ ┃ ┗ 📦 tp2855_v1.0.0.2.tar.gz
 ┃ ┣ 📂 Wrapper_1.4_Leipzig
 ┃ ┃ ┣ 📂 drivers
 ┃ ┃ ┃ ┣ 📂 tp2855
 ┃ ┃ ┃ ┗ 📂 vic
 ┃ ┃ ┣ 📂 include
 ┃ ┃ ┣ 📂 scripts
 ┃ ┃ ┣ 📜 Makefile
 ┃ ┃ ┗ 📜 README
 ┃ ┗ 📦 Wrapper_1.4_Leipzig.tar.gz
 ┣ 
```

&nbsp;

Build TP2855 driver

8. Enter `tp2855` folder
   ```shell
   cd Wrapper_1.4_Leipzig/drivers/tp2855/
   ```

9. Compile.
   ```shell
   make
   ```
   
10. After the compilation process is completed, one binary files, `TP2855.ko` will be generated.   
