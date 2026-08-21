# 🔰 Change Version

The OS version information written to `/etc/os-release` on the target device is controlled by `version.mk` located in the Buildroot directory.

&nbsp;

## File Location

```
01_BSP/02_Buildroot/Buildroot/version.mk
```

&nbsp;

## Fields

| Field | Description | Constraints |
|-------|-------------|-------------|
| `OS_NAME` | Human-readable OS name | Can contain spaces |
| `OS_VERSION` | Full version string shown to users | Can contain spaces |
| `OS_ID` | Machine-readable OS identifier | Lowercase, no spaces, only `a-z 0-9 . - _` |
| `OS_VERSION_ID` | Version used by scripts for comparison | Keep clean, no spaces |
| `PRETTY_NAME` | Auto-composed from `OS_NAME + OS_VERSION` | Do not set manually |

&nbsp;

## How to Change

Edit `version.mk`:

```makefile
OS_NAME       = MSI Buildroot
OS_VERSION    = msi-v1.0-2026.05.27
OS_ID         = msi_buildroot
OS_VERSION_ID = msi-v1.0-2026.05.27
```

Then rebuild to apply:

```shell
make target-post-image
```

&nbsp;

## Result

The updated values will be written to `/etc/os-release` on the target device:

```
NAME=MSI Buildroot
VERSION=msi-v1.0-2026.05.27
ID=msi_buildroot
VERSION_ID=msi-v1.0-2026.05.27
PRETTY_NAME="MSI Buildroot msi-v1.0-2026.05.27"
```

Verify on the target device:

```shell
cat /etc/os-release
```