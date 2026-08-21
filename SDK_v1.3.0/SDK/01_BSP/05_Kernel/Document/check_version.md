# 🔰 Check Kernel Version

Verify the running kernel version on the target device.

&nbsp;

## On the Target Device

#### `uname -r` — Kernel release string only

```shell
uname -r
```

**Output example:**
```
6.1.0-1
```

> `uname -r` outputs the ABI version (`VERSION.PATCHLEVEL.0-ABI`), which is fixed for kernel module compatibility. It is **not** the MSI version string.
<img width="100%" src="./Photos/uname_r.png">


&nbsp;

#### `uname -a` — Full info (architecture, build time, etc.)

```shell
uname -a
```

**Output example:**
```
Linux buildroot 6.1.0-1 #31 SMP PREEMPT 6.1.0-msi-v1.0 Thu May 28 13:24:44 CST 2026 aarch64 GNU/Linux
```
<img width="100%" src="./Photos/uname_a.png">


&nbsp;

#### `cat /proc/version` — Includes compiler version

```shell
cat /proc/version
```

**Output example:**
```
Linux version 6.1.0-1 (root@a67cdbc80835) (aarch64-linux-gcc.br_real (Buildroot Leipzig-SDK-v1.0-rc1) 11.4.0, GNU ld (GNU Binutils) 2.38) #31 SMP PREEMPT 6.1.0-msi-v1.0 Thu May 28 13:24:44 CST 2026
```
<img width="100%" src="./Photos/cat_proc_version.png">


&nbsp;

## Version String Breakdown

| Part | Example | Source |
|------|---------|--------|
| Base version | `6.1.42` | `Makefile` — `VERSION.PATCHLEVEL.SUBLEVEL` |
| MSI version suffix | `-msi-v1.0` | `version.mk` — `EXTRAVERSION` |
| Optional local suffix | *(empty)* | `.config` — `CONFIG_LOCALVERSION` (appended after EXTRAVERSION) |