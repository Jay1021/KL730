# SD Card Burn-In

## Prepare the required software and the image file  
1. Download the portable version of `Rufus`  
   [Link](https://github.com/pbatard/rufus/releases/download/v4.14/rufus-4.14p.exe) (Or follow the file path specified in the ECN document)  
   <img width="70%" src="../../../Photos/sdcard burn-in/download rufus.png">  

&nbsp;
2. Download the image file for burn-in  
   [\\172.16.113.59\NAS\Kneron\KL730\Burn In\SD Card Burn-In\sdcard-burnin-20260518.zip](\\172.16.113.59\NAS\Kneron\KL730\Burn In\SD Card Burn-In\sdcard-burnin-20260518.zip)  
   > MD5: 11c84ae5fc67257a69e6d6835a7052d5

   (Or follow the file path specified in the ECN document)  
   <img width="70%" src="../../../Photos/sdcard burn-in/download burn-in zip.png">

&nbsp;
3. Extract the burn-in file that you just downloaded  
   <img width="70%" src="../../../Photos/sdcard burn-in/extract burn-in zip.png">  

## Create a burn-in SD card  
1. Format the SD Card. Insert the SD card into the computer's card reader  
2. Open the Rufus that you just downloaded and configure the settings as follows  
   - Device: `Select your SD Card`  
   - Boot selection: `Non bootable`  
   - Partition scheme: `Super Floppy Disk`  
   - Volume label: `BOOTEXT`  
   - File system: `Large FAT32`  
   - Create extended label and icon files: `Disable`

   <img width="35%" src="../../../Photos/sdcard burn-in/rufus main settings.png">  

&nbsp;
3. Click `Start` once the configuration is complete  
   <img width="35%" src="../../../Photos/sdcard burn-in/rufus start.png">  

&nbsp;
4. The progress bar will turn green after the process is complete  
   <img width="35%" src="../../../Photos/sdcard burn-in/rufus complete.png">  

&nbsp;
5. Copy all the extracted burn-in files to the root directory of the SD Card  
   <img width="80%" src="../../../Photos/sdcard burn-in/copy burn-in file to sdcard.png">

&nbsp;
6. Safely eject the SD Card  
   <img width="80%" src="../../../Photos/sdcard burn-in/eject sdcard.png">

## Burn-in image to the MS-5T09  
1. Disconnect all power sources from the MS5T09, including the USB 3.0  

2. Set the `SW1` switch to [SD->SPI NAND Port 0 Quad] mode  
   - MS-5T09 0A   
     <img width="50%" src="../../../Photos/sdcard burn-in/ms5t09 0a sw1.png">  
   - MS-5T09 0B  
     <img width="20%" src="../../../Photos/sdcard burn-in/ms5t09 0b sw1.png">  

&nbsp;
3. Connect the MS5T09 to your computer using a debug cable  
   <img width="100%" src="../../../Photos/sdcard burn-in/connect debug cable.png">    

&nbsp;
4. Open Device Manager and find the COM port number for the debug cable  
   <img width="100%" src="../../../Photos/sdcard burn-in/windows com port number.png">  

&nbsp;
5. Open PuTTY and configure the settings as follows  
   - Serial line: {YOUR COM PORT NUMBER}
   - Speed: 115200
   - Connection type: Serial  

   <img width="50%" src="../../../Photos/sdcard burn-in/windows putty settings.png">

&nbsp;
6. Click `Open` once the configuration is complete  
   <img width="50%" src="../../../Photos/sdcard burn-in/windows putty open.png">

&nbsp;
7. Insert the prepared SD Card into the SD card slot on the MS5T09  
   <img width="80%" src="../../../Photos/sdcard burn-in/insert sdcard.png">

&nbsp;
8. Connect the power to the MS5T09  
   <img width="80%" src="../../../Photos/sdcard burn-in/connect power cable.png">

&nbsp;
9. If `Loading Environment from FAT...` is displayed, it indicates that the flashing process from the SD card has begun  
   <img width="100%" src="../../../Photos/sdcard burn-in/windows putty log 01.png">  

&nbsp;

&nbsp;
10. Below is the complete flashing log  
    If show  
    ```
    =======================================================
    =====              FLASH SUCCESS !!!              =====
    =======================================================
    ```
    it indicates that the flashing process was successful.  
    And when you see `Please remove to SD card and power off the device. Rebooting in 10s...`,  
    please remove the SD card as soon as possible  
    <img width="70%" src="../../../Photos/sdcard burn-in/windows putty log 02.png">  

&nbsp;
11. If show  
    ```
    ======================================================
    =====              FLASH FAILED !!!              =====
    ======================================================
    ```
    it means the flashing process has failed  
    <img width="50%" src="../../../Photos/sdcard burn-in/windows putty log 03.png">  

&nbsp;
12. After rebooting, if you see the following log, it indicates that the system has successfully booted up  
    ```
    ================================================
    *****              MSI Update              *****
    ================================================
    ```
    <img width="50%" src="../../../Photos/sdcard burn-in/windows putty log 04.png">