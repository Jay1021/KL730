![banner](../../../Photos/kernel%20banner.png)


<!--         🔥 Top News           -->
<!----------------------------------->
&emsp;
## <div align="center">🔥 Top News</div>

`2026-03-02` `v6.1.42-msi-2` Kernel: update config for MSI-2 and DS1307 RTC

✨ New Features
- **Kernel local version suffix**
    - Change CONFIG_LOCALVERSION from "-msi-1" to "-msi-2"
    - Modified files: .config
    - UTS_VERSION updated from 6.1.42-1-msi-1 to 6.1.42-1-msi-2, along with build number and timestamp

- **RTC driver settings**
    - Enable DS1307 RTC driver
        - CONFIG_RTC_DRV_DS1307: not set → y
        - Modified files: .config
    - Enable DS1307 century support
        - CONFIG_RTC_DRV_DS1307_CENTURY: added and set to y
        - Modified files: .config
    - Disable SGC RTC driver
        - CONFIG_RTC_DRV_SGC: y → not set
        - Modified files: .config

`2026-02-25` `v6.1.42-msi-1` First release.