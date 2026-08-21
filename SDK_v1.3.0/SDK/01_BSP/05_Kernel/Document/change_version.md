# 🔰 Change Kernel Version

The kernel version suffix is controlled by `version.mk` located in the Kernel directory.

&nbsp;

## File Location

```
01_BSP/05_Kernel/Kernel/version.mk
```

&nbsp;

## Field

| Field | Description | Constraints |
|-------|-------------|-------------|
| `EXTRAVERSION` | MSI version suffix appended after the base version | Starts with `-`, no spaces (e.g. `-msi-v1.0`) |

> `VERSION`, `PATCHLEVEL`, and `SUBLEVEL` are defined in the Makefile (`6.1.42`) and should not be changed here unless intentionally changing the base kernel version.

&nbsp;

## How to Change

Edit `EXTRAVERSION` in `version.mk`:

```makefile
EXTRAVERSION = -msi-v1.0
```

Then rebuild to apply:

```shell
make
```

&nbsp;

## Result

The full kernel version string is composed as:

```
VERSION.PATCHLEVEL.SUBLEVEL + EXTRAVERSION
→ 6.1.42-msi-v1.0
```

Verify on the target device after flashing:

```shell
uname -a
```

**Output example:**
```
Linux buildroot 6.1.0-1 #N SMP PREEMPT 6.1.42-msi-v1.0 Thu May 28 ... aarch64 GNU/Linux
```

The kernel version string (`6.1.42-msi-v1.0`) appears in the version field of `uname -a`.

> **Note:** `uname -r` outputs `6.1.0-1`, which is a fixed ABI version used for kernel module compatibility. It is not affected by `version.mk`.

&nbsp;

## CONFIG_LOCALVERSION

`CONFIG_LOCALVERSION` in `.config` is appended **after** `EXTRAVERSION` in the version field.

```
6.1.42-msi-v1.0  +  CONFIG_LOCALVERSION
```

Set it to empty to avoid an unintended suffix:

```
CONFIG_LOCALVERSION=""
```