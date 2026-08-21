![banner](./Photos/ubifs%20banner.png)

# 🔰 Generate UBIFS Image

We will use Ubuntu to generate the UBIFS image.  
Before generating the UBIFS image, install the required tool.

1. Install `mkfs.ubifs`.
   ```shell
   sudo apt-get update && sudo apt-get install -y mtd-utils
   ```
   <img width="100%" src="./Photos/ubifs/install_mkfs_ubifs.png">

   > If skipped, you will encounter: `bash: mkfs.ubifs: command not found`

&nbsp;


Starting to generate the UBIFS image.

2. Navigate to the parent directory of the folder you want to package.
   ```shell
   cd {PARENT_DIR_PATH}
   ```

   <details>
      <summary>Example</summary>

      The folder to be packaged (`MSI_E_Mirror_UBIFS`) has the following structure:
      ```
      UBIFS/
        └── MSI_E_Mirror_UBIFS/
                  ├── etc/
                  └── leipzig/
      ```

      Navigate to the parent directory `SDK`:
      ```shell
      cd ./UBIFS
      ```
      <img width="100%" src="./Photos/ubifs/navigate_parent_dir.png">
      
   </details>

&nbsp;

3. Create the UBIFS filesystem image.
   ```shell
   mkfs.ubifs -F -r {INPUT_DIR} -m {PAGE_SIZE} -e {LEB_SIZE} -c {LEB_COUNT} -o {OUTPUT_FILE}.ubifs
   ```

   | Parameter | Description |
   |-----------|-------------|
   | `-m` | NAND page size (from geometry) |
   | `-e` | Logical eraseblock size (PEB - 2 × page) |
   | `-c` | Total eraseblocks in this partition |
   | `-r` | Input directory |
   | `-F` | Force overwrite existing file |

   <details>
      <summary>Example</summary>

      ```shell
      mkfs.ubifs -F -r MSI_E_Mirror_UBIFS -m 2048 -e 126976 -c 1670 -o msi_e_mirror.ubifs
      ```
      <img width="100%" src="./Photos/ubifs/msi_e_mirror_ubifs.png">
   </details>

&nbsp;

4. Create a configuration file `ubi.cfg` with the following content.
   ```shell
   vi ubi.cfg
   ```

   Content of `ubi.cfg`:
   ```properties
   [ubifs]
   mode=ubi
   image={OUTPUT_FILE}.ubifs
   vol_id=0
   vol_type=dynamic
   vol_name=ubi0_0
   vol_flags=autoresize
   ```

   <details>
      <summary>Example</summary>

      ```shell
      vi ubi.cfg
      ```

      Content of `ubi.cfg`:
      ```properties
      [ubifs]
      mode=ubi
      image=msi_e_mirror.ubifs
      vol_id=0
      vol_type=dynamic
      vol_name=ubi0_0
      vol_flags=autoresize
      ```
      <img width="100%" src="./Photos/ubifs/ubi.cfg.png">
   </details>

&nbsp;

5. Then use `ubinize` to wrap the UBIFS image into a UBI container.
   ```shell
   ubinize -o {OUTPUT_FILE}.img -m {PAGE_SIZE} -p {PEB_SIZE} -s {SUB_PAGE_SIZE} -O {VID_OFFSET} ubi.cfg
   ```

   | Parameter | Description |
   |-----------|-------------|
   | `-o` | Output filename |
   | `-m` | Minimum I/O unit (page size) |
   | `-p` | Physical eraseblock size |
   | `-s` | Sub-page size (usually 512 B) |
   | `-O` | VID header offset (normally equal to page size) |

   <details>
      <summary>Example</summary>

      ```shell
      ubinize -o msi_e_mirror_ubifs.img -m 2048 -p 128KiB -s 2048 -O 2048 ubi.cfg
      ```
      <img width="100%" src="./Photos/ubifs/ubinize.png">
   </details>

&nbsp;

6. Verify the image was created successfully.
   ```shell
   ls -lh {OUTPUT_FILE}.img
   ```

   <details>
      <summary>Example</summary>

      ```shell
      ls -lh msi_e_mirror_ubifs.img
      ```
      <img width="100%" src="./Photos/ubifs/msi_e_mirror_ubifs_img.png">
   </details>

&nbsp;

The final directory structure should look like this:
```
UBIFS/
  ├── MSI_E_Mirror_UBIFS/
  │     ├── etc/
  │     └── leipzig/
  ├── ubi.cfg
  ├── msi_e_mirror.ubifs
  └── msi_e_mirror_ubifs.img
```
