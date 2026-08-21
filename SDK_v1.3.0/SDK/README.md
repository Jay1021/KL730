![banner](Photos/kl730%20banner.png)


<!------------------------------------------------>
<!-------          🚀 Application         ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🚀 Application</div>

> See [02_APP/02_Software_Tool_Kit/SDK/](02_APP/02_Software_Tool_Kit/SDK/README.md) for the full application guide.

&nbsp;


<!------------------------------------------------>
<!-------           🐧 OS / BSP           ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🐧 OS / BSP</div>

| Component  | Directory                                      |
|------------|------------------------------------------------|
| Buildroot  | [01_BSP/02_Buildroot](./01_BSP/02_Buildroot)   |
| TF-A       | [01_BSP/03_TF-A](./01_BSP/03_TF-A)             |
| U-Boot     | [01_BSP/04_U-Boot](./01_BSP/04_U-Boot)         |
| Kernel     | [01_BSP/05_Kernel](./01_BSP/05_Kernel)         |
| SignTool   | [01_BSP/06_SignTool](./01_BSP/06_SignTool)     |

&nbsp;


<!------------------------------------------------>
<!-------            📦 Release           ------->
<!------------------------------------------------>
&emsp;
# <div align="center">📦 Release</div>

| Release                                          | Document                                                                                  |
|--------------------------------------------------|-------------------------------------------------------------------------------------------|
| MS5T09 SDCard Burn-In | [📄 ms5t09_sdcard_burn_in_release.md](./MSI/Document/ms5t09_sdcard_burn_in_release.md) |

&nbsp;


<!------------------------------------------------>
<!-------           🗺 Roadmap            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🗺 Roadmap</div>

### 🐛 Known Issues
- .

### ✨ Planned Features
- SD Card Hot-Plug Support — detect insertion/removal at runtime and re-initialize record function without reboot [#21]
- Boot Animation / Boot Screen — display branded splash screen during startup [#22]
- E-Mirror UI Enhancements — recording status indicator, SD card status indicator, time settings, advanced settings password protection [#23]

&nbsp;


<!------------------------------------------------>
<!-------          🕐 System Time         ------->
<!------------------------------------------------>
&emsp;
# <div align="center">🕐 System Time</div>

### Check System Time

Display the current system time:

```bash
date
```


### Check Hardware RTC Time

Display the current time stored in the hardware RTC:

```bash
hwclock -r
```


### Set System Time Manually

Use the `date` command to set the system time (requires root privileges):

```bash
date -s "YYYY-MM-DD HH:MM:SS"
```

Example:
```bash
date -s "2026-05-25 14:30:00"
```


### Sync to Hardware RTC

After setting the system time, write it to the hardware RTC to prevent time loss after reboot:

```bash
hwclock -w
```


### Restore System Time from RTC

Read the time from the RTC and apply it to the system at boot:

```bash
hwclock -s
```
