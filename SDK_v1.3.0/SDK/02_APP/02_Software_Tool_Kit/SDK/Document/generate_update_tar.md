## 🔰 How To Generate update.tar

Use [`generate_update_tar.sh`](../sdk/apps/vmf_nnm/solution/msi_update/generate_update_tar.sh) to pack a source directory into `update.tar`.

The source directory must contain the following subdirectories:

```
<source_dir>/
     ├── etc/
     └── leipzig/
```

**Synopsis**

```
./generate_update_tar.sh -s <source_dir> [-o <output_dir>]
```

**Options**

| Option            | Description                                      | Default            |
|-------------------|--------------------------------------------------|--------------------|
| `-s <source_dir>` | Source directory to pack into update.tar (required) | —               |
| `-o <output_dir>` | Output directory for update.tar (optional)       | Current directory  |
| `-h`              | Show help message                                | —                  |

**Example**

```sh
# Output to current directory
./generate_update_tar.sh -s ./my_firmware/

# Specify output directory
./generate_update_tar.sh -s ./my_firmware/ -o /tmp
```