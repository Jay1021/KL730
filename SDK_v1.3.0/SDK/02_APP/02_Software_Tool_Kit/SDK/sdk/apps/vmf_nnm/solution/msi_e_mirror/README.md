<div align="center">
  <img width="100%" src="./Photos/E Mirror.png">
</div>


<!--------------------------------------------->
<!-------          ‍🔥 Top News          ------->
<!--------------------------------------------->
&emsp;
## <div align="center">🔥 Top News</div>

`2026-05-25` `v1.7.2.2336-beta` Replace DMA record icon with CPU-drawn circle, add watchdog, and improve debug crash capture

> This release requires
>   - Kernel version > 6.1.42-1-msi-2
>   - DTB version > v6.1.42-1-msi-3
>   - MCU FW version > MS5T09_20260507_B_V0.01

&emsp;  
✨ New Features
- **CPU-Drawn Record Indicator**: Record status is now drawn directly on the YUV canvas using `draw_circle_on_yuv_image()` (red blinking when recording, gray when idle), eliminating dependency on pre-loaded PNG image assets.
- **Watchdog Enabled by Default**: The startup script now passes `-w` to enable the watchdog automatically.

&emsp;  
🛠 Improvements
- **Configurable Build Mode (APP_MODE)**: CMakeLists.txt now accepts an externally injected `APP_MODE` variable (release/beta/alpha), updating `version.h` suffix without editing build files.
- **Core Dump + Unified ASan Log Directory**: Debug builds now capture core dumps under `/mnt/flash/leipzig/msi/.logs/core` and consolidate ASan logs under `/mnt/flash/leipzig/msi/.logs/asan`.
- **PIP2 Settings-Mode Display Fix**: Fixed a bug where the display was not updated when entering settings mode due to a misplaced `continue`.

&emsp;  
🐞 Bug Fixes
- **Socket Path Buffer Overflow**: Reduced `_socketSockPath` buffer from 256 to 108 bytes (matching `sun_path` limit) and replaced `strncpy` with `snprintf` to prevent buffer overread.

&emsp;

`2026-05-20` [`v1.6.1.2331`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.6.1.2331) Add msi_record integration, POWEROFF mode, and PIP2 fast escalation  
`2026-04-13` [`v1.5.1.2294`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.5.1.2294) This release introduces a graceful ACC-off shutdown flow with animated PIP2 feedback, improves system signal handling, and enriches the debug overlay with MCU firmware version information.  
`2026-02-25` [`v1.4.1.2247`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.4.1.2247)
This release focuses on improving system robustness with a newly integrated watchdog mechanism and enhancing debuggability through richer runtime telemetry. It also introduces an on-screen debug overlay that surfaces key system information such as memory usage, OS versions, and FPS to assist with performance monitoring and field diagnostics.  
`2026-02-05` [`v1.3.1.2227`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.3.1.2227) 
This release focuses on enhancing the visual experience with the new Auto Dimming feature and
significantly improving system stability by addressing critical memory issues. We have also refined the user interface
for better responsiveness and intuitive interaction.  
`2026-02-03` `v1.1.4.2225` Fix memory crashes by long running process.  
`2026-01-14` `v1.1.3.2205` Add warning sound and setting test sound in config.  
`2026-01-13` `v1.1.2.2204` Add set mirror side setting. Add show version in setting menu.  
`2025-25-26` `v1.1.1.2186` First version.  



<!--------------------------------------------->
<!-------          ‍📔 UI Flow           ------->
<!--------------------------------------------->
&emsp;
## <div align="center">📔️ UI Flow</div>

- [Link](https://www.figma.com/design/q8n7gTP68GMTdioBnzN7aW/202503_E-Mirror_Demo?node-id=2383-4874&t=GQj8NA9KVnMTI8k2-0)  
- [Png](./UI%20Flow/E%20Mirror_UI%20flow20260121.png) 



<!--------------------------------------------->
<!-------        ‍🔀 Flow Chart          ------->
<!--------------------------------------------->
&emsp;
## <div align="center">‍🔀 Flow Chart</div>
```mermaid
graph TD
    Start([Start main]) --> InitSys[系統初始化:<br/>Watchdog, 獲取 Kernel/DTB 版本, 設定 Signal]
    InitSys --> ParseArgs[解析參數 getopt & 載入所有 Config 檔案<br/>msiEMirrorConfig, sensor, model, voc...]
    ParseArgs --> InitHW[初始化硬體周邊狀態:<br/>喇叭音量, 螢幕亮度, 左右邊設定]
    InitHW --> InitVSRC[初始化影像來源 Video Source<br/>相機, SSM Reader, IFP, Encoder]
    InitVSRC --> InitNNM[初始化 AI 模型推論環境 NNM<br/>載入模型, 準備 FIFO Queue]
    InitNNM --> InitDMA[初始化 DMA 傳輸與 ISP Rotate<br/>分配記憶體傳輸通道]
    InitDMA --> InitVOC[初始化影像輸出 VOC<br/>Video Display]
    
    InitVOC --> CreateThreads{建立多個執行緒<br/>pthread_create}
    
    CreateThreads --> T_VOC[VOC Thread: 主畫面影像合成與顯示]
    CreateThreads --> T_PIP1[PIP1 Thread: 子畫面1 警告圖示與UI顯示]
    CreateThreads --> T_PIP2[PIP2 Thread: 子畫面2 側邊閃爍警告]
    CreateThreads --> T_ENC[Encoder Thread: 影像編碼指令處理]
    CreateThreads --> T_NNM[Model Inference Thread: AI 模型物件偵測]
    CreateThreads --> T_BTN[Button Event Thread: 實體按鍵事件監聽]
    CreateThreads --> T_SET[Settings Thread: 設定選單繪製與邏輯]
    CreateThreads --> T_SPK[Speaker Thread: 警示音播放]
    CreateThreads --> T_DIM[Auto Dimming Thread: 螢幕背光調節]
    CreateThreads --> T_LOG[Log Message Thread: 狀態記錄]
    CreateThreads --> T_REC[MSI Record Client Thread: 監控與控制 msi_record 錄影狀態]
    
    T_VOC --> JoinThreads
    T_PIP1 --> JoinThreads
    T_PIP2 --> JoinThreads
    T_ENC --> JoinThreads
    T_NNM --> JoinThreads
    T_BTN --> JoinThreads
    T_SET --> JoinThreads
    T_SPK --> JoinThreads
    T_DIM --> JoinThreads
    T_LOG --> JoinThreads
    T_REC --> JoinThreads
    
    JoinThreads{等待執行緒結束<br/>pthread_join} --> Cleanup[釋放所有資源<br/>DMA, VOC, NNM, Memory, Sensor...]
    Cleanup --> End([Exit])

```