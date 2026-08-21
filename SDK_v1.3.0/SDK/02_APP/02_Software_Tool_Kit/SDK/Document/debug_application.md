# 🔰 Debug Application

Two debug methods are available to help identify errors and crashes:

- **ASAN (AddressSanitizer)** — Detects memory errors such as buffer overflows, use-after-free, and memory leaks at runtime.
- **GDB (GNU Debugger)** — Allows step-by-step execution and inspection of the program state to identify the exact location of a crash.

The following applications currently support debug:

| Application    | ASAN | GDB |
|----------------|:----:|:---:|
| `msi_e_mirror` |  ✅   |  ✅  |
| `msi_record`   |  ✅   |  ✅  |

&nbsp;

## ASAN (AddressSanitizer)

ASAN is automatically enabled when building with the **Debug** build type (option `2` in step 6).  
It detects memory errors such as buffer overflows and use-after-free at runtime, and writes a crash log to the device.

1. Build the application with **Debug** build type.  
   When prompted in step 6, select option `2`.

2. Deploy the binary to the device and run with the `-d` flag to enable debug mode.

   **msi_e_mirror**
   ```shell
   ./start_msi_e_mirror.sh -d
   ```

   **msi_record**
   ```shell
   ./start_msi_record.sh -d
   ```

3. If a memory error or crash occurs, ASAN will automatically write a log file to the device at:

   | Application | Log Path |
   |-------------|----------|
   | `msi_e_mirror` | `/mnt/flash/leipzig/msi/.logs/asan/asan_log_YYYYMMDD_HHMMSS.msi_e_mirror.<pid>` |
   | `msi_record` | `/mnt/flash/leipzig/msi/.logs/asan/asan_log_YYYYMMDD_HHMMSS.msi_record.<pid>` |

4. Retrieve the log file from the device and inspect the report to identify the error location and call stack.

&nbsp;

## GDB (GNU Debugger)

GDB post-mortem debugging uses a **core dump** generated on the device when the app crashes.  
Build with **Debug** build type to get full debug symbols (`-O0 -g3`). Avoid **RelWithDebInfo** for GDB as `-O3` optimization causes the debugger to jump around unexpectedly.

1. Build the application with **Debug** build type.  
   When prompted in step 6, select option `2`.

2. Deploy the binary to the device and run with the `-d` flag to enable core dump.

   **msi_e_mirror**
   ```shell
   ./start_msi_e_mirror.sh -d
   ```

   **msi_record**
   ```shell
   ./start_msi_record.sh -d
   ```

3. When the app crashes, a core dump file is automatically saved to the device at:

   | Application | Core Dump Path |
   |-------------|----------------|
   | `msi_e_mirror` | `/mnt/flash/leipzig/msi/.logs/core/core.msi_e_mirror.<pid>.<timestamp>` |
   | `msi_record` | `/mnt/flash/leipzig/msi/.logs/core/core.msi_record.<pid>.<timestamp>` |

4. On the device, use GDB to analyze the core dump.

   **msi_e_mirror**
   ```shell
   gdb ./kp_firmware/msi_e_mirror/msi_e_mirror \
     /mnt/flash/leipzig/msi/.logs/core/core.msi_e_mirror.<pid>.<timestamp>
   ```

   **msi_record**
   ```shell
   gdb ./kp_firmware/msi_record/msi_record \
     /mnt/flash/leipzig/msi/.logs/core/core.msi_record.<pid>.<timestamp>
   ```

5. Use the following commands inside GDB to inspect the crash:

   | Command               | Description                                               |
   |-----------------------|-----------------------------------------------------------|
   | `bt`                  | Print backtrace (call stack)                              |
   | `frame <N>`           | Switch to stack frame N                                   |
   | `info locals`         | Show local variables in current frame                     |
   | `print <var>`         | Print value of a variable                                 |
   | `info sharedlibrary`  | Show shared libraries and whether their symbols are loaded |

&nbsp;

### Helper Script

> **Tip:** Instead of the manual `gdb` command in step 4, use the `gdb_core.sh` helper script.  
> It lists all available core files for selection and automatically sets up shared library paths.
>
> **msi_e_mirror**
> ```shell
> ./kp_firmware/msi_e_mirror/gdb_core.sh
> ```
>
> **msi_record**
> ```shell
> ./kp_firmware/msi_record/gdb_core.sh
> ```
>
> | Option            | Description                                           |
> |-------------------|-------------------------------------------------------|
> | `-c <core_file>`  | Specify core file directly (skip the selection menu)  |
> | `-b <binary>`     | Use a different binary (e.g. one with debug symbols)  |