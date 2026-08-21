# 🔰 Check U-Boot Version

Verify the U-Boot version on the target device.

An init script reads the U-Boot version string directly from flash at every boot  
and writes it to `/tmp/uboot-version`. `/etc/uboot-version` is a symlink that points there.

&nbsp;

## How It Works

| Component | Description |
|-----------|-------------|
| `/etc/init.d/S00uboot-version` | Init script that runs at every boot |
| `/proc/mtd` | Used to locate the `"U-Boot"` flash partition |
| `/dev/mtd<N>ro` | Read-only access to the U-Boot flash partition |
| `/tmp/uboot-version` | Version string written here (tmpfs, writable) |
| `/etc/uboot-version` | Symlink → `/tmp/uboot-version` |

&nbsp;

## Setup (One-Time)

The following files are already in the rootfs overlay. This section documents what was set up and how to apply it.

**Files in rootfs overlay:**

| File | Type | Description |
|------|------|-------------|
| `board/vatics/leipzig/rootfs-overlay/etc/init.d/S00uboot-version` | Script | Detects U-Boot version from flash at boot |
| `board/vatics/leipzig/rootfs-overlay/etc/uboot-version` | Symlink → `/tmp/uboot-version` | Entry point for reading the version |

**Apply to target and rebuild rootfs:**

1. Copy the overlay files into the build output:
   ```shell
   cp board/vatics/leipzig/rootfs-overlay/etc/init.d/S00uboot-version \
      output/target/etc/init.d/
   cp -P board/vatics/leipzig/rootfs-overlay/etc/uboot-version \
      output/target/etc/
   ```

2. Rebuild the rootfs image:
   ```shell
   make target-post-image
   ```

3. Flash the new rootfs to the target device and reboot.

> After setup, whenever U-Boot is updated and the device reboots, `/etc/uboot-version` will automatically reflect the new version. No Buildroot rebuild is needed.

&nbsp;

## On the Target Device

```shell
cat /etc/uboot-version
```

**Output example:**
```
2021.10-msi-v1.0-20260601
```