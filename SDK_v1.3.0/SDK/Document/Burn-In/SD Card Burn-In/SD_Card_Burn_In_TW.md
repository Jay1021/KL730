# SD 卡燒錄

## 準備所需軟體與映像檔案  
1. 下載可攜式版本的 `Rufus`  
   [連結](https://github.com/pbatard/rufus/releases/download/v4.14/rufus-4.14p.exe)（或依照 ECN 文件中指定的檔案路徑）  
   <img width="70%" src="../../../Photos/sdcard burn-in/download rufus.png">  

&nbsp;
2. 下載用於燒錄的映像檔案  
   [\\172.16.113.59\NAS\Kneron\KL730\Burn In\SD Card Burn-In\sdcard-burnin-20260518.zip](\\172.16.113.59\NAS\Kneron\KL730\Burn In\SD Card Burn-In\sdcard-burnin-20260518.zip)     
   > MD5: 11c84ae5fc67257a69e6d6835a7052d5

   （或依照 ECN 文件中指定的檔案路徑）  
   <img width="70%" src="../../../Photos/sdcard burn-in/download burn-in zip.png">

&nbsp;
3. 解壓縮剛下載的燒錄檔案  
   <img width="70%" src="../../../Photos/sdcard burn-in/extract burn-in zip.png">  

## 建立燒錄用 SD 卡  
1. 格式化 SD 卡。將 SD 卡插入電腦的讀卡機  
2. 開啟剛下載的 Rufus 並依照以下設定進行配置  
   - Device: `Select your SD Card`  
   - Boot selection: `Non bootable`  
   - Partition scheme: `Super Floppy Disk`  
   - Volume label: `BOOTEXT`  
   - File system: `Large FAT32`  
   - Create extended label and icon files: `Disable`

   <img width="35%" src="../../../Photos/sdcard burn-in/rufus main settings.png">  

&nbsp;
3. 設定完成後點選 `START`  
   <img width="35%" src="../../../Photos/sdcard burn-in/rufus start.png">  

&nbsp;
4. 進度條變為綠色表示流程已完成  
   <img width="35%" src="../../../Photos/sdcard burn-in/rufus complete.png">  

&nbsp;
5. 將所有解壓縮後的燒錄檔案複製到 SD 卡的根目錄  
   <img width="80%" src="../../../Photos/sdcard burn-in/copy burn-in file to sdcard.png">

&nbsp;
6. 安全退出 SD 卡  
   <img width="80%" src="../../../Photos/sdcard burn-in/eject sdcard.png">

## 將映像燒錄至 MS-5T09  
1. 斷開 MS5T09 的所有電源，包含 USB 3.0  

2. 將 `SW1` 撥動開關切換至 [SD->SPI NAND Port 0 Quad] 模式  
   - MS-5T09 0A   
     <img width="50%" src="../../../Photos/sdcard burn-in/ms5t09 0a sw1.png">  
   - MS-5T09 0B  
     <img width="20%" src="../../../Photos/sdcard burn-in/ms5t09 0b sw1.png">  

&nbsp;
3. 使用 Debug Cable 將 MS5T09 連接至電腦  
   <img width="100%" src="../../../Photos/sdcard burn-in/connect debug cable.png">    

&nbsp;
4. 開啟裝置管理員，找到除錯線對應的 COM 埠號碼  
   <img width="100%" src="../../../Photos/sdcard burn-in/windows com port number.png">  

&nbsp;
5. 開啟 PuTTY 並依照以下設定進行配置  
   - Serial line: {您的 COM 埠號碼}
   - Speed: 115200
   - Connection type: Serial  

   <img width="50%" src="../../../Photos/sdcard burn-in/windows putty settings.png">

&nbsp;
6. 設定完成後點選 `Open`  
   <img width="50%" src="../../../Photos/sdcard burn-in/windows putty open.png">

&nbsp;
7. 將準備好的 SD Card 插入 MS5T09 上的 SD 卡槽  
   <img width="80%" src="../../../Photos/sdcard burn-in/insert sdcard.png">

&nbsp;
8. 連接 MS5T09 的電源  
   <img width="80%" src="../../../Photos/sdcard burn-in/connect power cable.png">

&nbsp;
9. 若顯示 `Loading Environment from FAT...`，表示從 SD 卡開始進行燒錄程序  
   <img width="100%" src="../../../Photos/sdcard burn-in/windows putty log 01.png">  

&nbsp;

&nbsp;
10. 以下為完整的燒錄日誌  
    若顯示  
    ```
    =======================================================
    =====              FLASH SUCCESS !!!              =====
    =======================================================
    ```
    表示燒錄程序成功完成。  
    當看到 `Please remove to SD card and power off the device. Rebooting in 10s...` 時，  
    請盡快取出 SD 卡  
    <img width="70%" src="../../../Photos/sdcard burn-in/windows putty log 02.png">  

&nbsp;
11. 若顯示  
    ```
    ======================================================
    =====              FLASH FAILED !!!              =====
    ======================================================
    ```
    表示燒錄程序失敗  
    <img width="50%" src="../../../Photos/sdcard burn-in/windows putty log 03.png">  

&nbsp;
12. 重新開機後，若看到以下日誌，表示系統已成功啟動  
    ```
    ================================================
    *****              MSI Update              *****
    ================================================
    ```
    <img width="50%" src="../../../Photos/sdcard burn-in/windows putty log 04.png">