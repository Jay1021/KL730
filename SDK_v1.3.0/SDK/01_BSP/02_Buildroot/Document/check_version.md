# 🔰 Check Buildroot Version

Verify the OS version on the target device.

&nbsp;

## On the Target Device

```shell
cat /etc/os-release
```

**Output example:**
```
NAME=MSI Buildroot
VERSION=msi-v1.0-2026.05.27
ID=msi_buildroot
VERSION_ID=msi-v1.0-2026.05.27
PRETTY_NAME="MSI Buildroot msi-v1.0-2026.05.27"
```
<img width="100%" src="./Photos/cat_etc_os_release.png">


&nbsp;

## Fields

| Field | Description |
|-------|-------------|
| `NAME` | Human-readable OS name |
| `VERSION` | Full version string shown to users |
| `ID` | Machine-readable OS identifier (lowercase, no spaces) |
| `VERSION_ID` | Version used by scripts for comparison |
| `PRETTY_NAME` | Auto-composed from `NAME + VERSION` |