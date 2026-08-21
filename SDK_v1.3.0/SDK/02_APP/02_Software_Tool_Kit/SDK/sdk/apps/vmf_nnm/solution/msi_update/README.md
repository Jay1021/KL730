<div align="center">
  <img width="100%" src="./Photos/msi%20update%20banner.png">
</div>

<!--------------------------------------------->
<!-------          ‍🔥 Top News          ------->
<!--------------------------------------------->
&emsp;
# <div align="center">🔥 Top News</div>

`2026-05-26` `v1.2.1.2336-beta` Build system refactor and injectable APP_MODE

&emsp;  
🛠 Improvements
- **Injectable APP_MODE**: CMakeLists.txt now accepts an externally injected `APP_MODE` variable (release/beta/alpha), eliminating the need to edit build files to switch modes.
- **Compile-time VERSION macro**: `version.h` now defines `VERSION` as a compile-time macro composed from `VERSION_MAJOR`, `VERSION_MINOR`, `VERSION_PATCH`, `BUILD_DATE`, and `APP_MODE`, removing the static string that required manual updates.

&emsp;

`2026-05-15` [`v1.1.1.2323`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.1.1.2323) Fix log.h include path following msi_common directory restructure  

&emsp;

<!------------------------------------------------>
<!-------           📔 Document            ------->
<!------------------------------------------------>
&emsp;
# <div align="center">📔️ Document</div>

| Title                       | Description                                          |                         Link                          |
|-----------------------------|------------------------------------------------------|:-----------------------------------------------------:|
| 🔰 Generate update.tar      | How to pack a source directory into update.tar       | [📄](../../../../../Document/generate_update_tar.md) |

