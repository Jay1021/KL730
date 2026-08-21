<div align="center">
  <img width="100%" src="./Photos/MSI%20Record.png">
</div>


<!--------------------------------------------->
<!-------          ‍🔥 Top News          ------->
<!--------------------------------------------->
&emsp;
## <div align="center">🔥 Top News</div>

`2026-05-25` `v1.2.1.2336-beta` Build system refactor: injectable APP_MODE and compile-time VERSION macro

🛠 Improvements
- **Injectable APP_MODE Build Parameter**: CMake now accepts `-DAPP_MODE=release|beta|alpha` at build time, removing the need to edit `CMakeLists.txt` to change build type.
- **Compile-Time VERSION String**: `version.h` now assembles the full version string from separate `BUILD_DATE` and `APP_MODE` macros via preprocessor stringification, eliminating the manually maintained literal.

&emsp;

`2026-05-07` [`v1.1.1.2318`](https://acs-ultron2/sw3/software/e-mirror/kneron-kl730/SDK_v1.3.0/-/releases/1.1.1.2318) Controller refactor, status broadcast, intermediate states, and YUV utilities

<details>
<summary>2026-05-04 v1.1.1.2315 Timestamp export activation and recording startup fix</summary>

`2026-05-04` `v1.1.1.2315`

🛠 Improvements
- **Immediate Recording Start on Launch**: `forceSwapOnNextIDR` is now initialized to `1`, so the first recording file opens on the very first IDR frame at startup — eliminating the idle swap-cycle delay seen in previous builds.
- **Frame Timestamp Export Activated**: The per-frame timestamp file feature is now fully wired; the `fopen` call was previously commented out.
- **Default Config Enables Timestamp Output**: `msi_record_config.ini` now ships with `save_timestamp = 1` and `timestamp_path = /mnt/sd/msi/video/camera1/timestamp.csv` enabled by default.

</details>

<details>
<summary>2026-04-30 v1.1.1.2311 Controller loop mode, socket response info, IDR detection utility</summary>

`2026-04-30` `v1.1.1.2311`

✨ New Features
- **Controller Loop Mode**: Added `-l` flag to `msi_record_controller` — keeps sending the same command every second until Ctrl+C, useful for live status monitoring.

🛠 Improvements
- **Socket Response Info**: Added `MSI_RECORD_INFO_T` (`width`, `height`, `fps`, `recordedMs`) to `MSI_RECORD_SOCKET_RES_T`, letting callers inspect video properties and real-time clip duration in every response.
- **Real-Time Recording Duration**: `recordedMs` now updates per video frame via `lastReceivedFrameMs` (≈30 Hz) instead of once per writer batch (~every 10 s).
- **IDR Detection Utility**: Extracted inline IDR detection into `msi_record_is_idr(const SRB_DATA_BUF_T *)` in `record_utils.c`, reusable across modules.
- **camelCase Struct Fields**: Renamed socket protocol fields to camelCase (`request_id` → `requestId`).

</details>

<details>
<summary>2026-04-29 v1.1.1.2310 First release of MSI Record</summary>

`2026-04-29` `v1.1.1.2310` First release of MSI Record.

✨ New Features
- **MP4v2 Recording**: Receives H.264 / H.265 / JPEG video and AAC audio bitstreams and writes them to MP4v2 container files with configurable FPS, per-clip duration, and maximum file size.
- **Double-Buffer Architecture**: Lock-free ping-pong buffer design decouples the receiver threads from the writer thread, minimising dropped frames under I/O load.
- **Pause / Resume**: Cleanly flushes buffered data to file and closes the current clip on pause; resumes from a fresh IDR frame on resume, eliminating frozen-frame artefacts.
- **Cyclic Storage**: Background checker thread periodically monitors free space and deletes the oldest recording files to keep usage below a configurable threshold.
- **Unix Domain Socket Control**: Accepts `GET_STATUS`, `PAUSE`, `RESUME`, and `SHUTDOWN` commands from any local process via a fixed-size request/response protocol.
- **Multi-Instance Support**: The `-u <uid>` flag scopes the socket path and log filenames so multiple instances can run concurrently on the same device.
- **SCM / SRB Source Selection**: Supports both SRB (default) and SCM bitstream memory backends via the `-t` flag.
- **Frame Timestamp Export**: Optionally writes per-frame nanosecond timestamps to a text file for external time-axis alignment.
- **Log File Management**: Writes logs to a dated file with configurable level, total size cap, and automatic cleanup of old log files.

</details>

&emsp;

<!--------------------------------------------->
<!-------         📔 Document           ------->
<!--------------------------------------------->
&emsp;
## <div align="center">📔️ Document</div>

## 🎥 msi_record

A recording application that receives video/audio bitstreams and writes them to MP4 container files. Controlled at runtime via Unix Domain Socket.

### 📌 How To Use

#### Command

```bash
msi_record -c <msi_record_config.ini> -l <msi_log_config.ini> [options]
```

| Option | Description |
|--------|-------------|
| `-c <file>` | MSI Record config file **(required)** |
| `-l <file>` | Log config file **(required)** |
| `-u <uid>` | Instance UID — appended to the log filename and socket path when running multiple instances |
| `-t 0\|1` | Bitstream memory type: `0` = SRB (default), `1` = SCM |
| `-h` | Print usage |

**Example:**
```bash
msi_record -c /etc/msi_record_config.ini -l /etc/msi_log_config.ini -u cam0
```

&emsp;
#### msi_record_config.ini

```ini
[General]
# Recording output
path             = /tmp/msi_record/videoclips  # output directory
container_type   = 2      # 2=MP4v2 (only supported value)
fps              = 30     # must match the actual video source FPS
duration         = 120    # seconds per file
maximum_file_size = 0     # MB per file (0 = unlimited)

# Video source
receive_video        = 1
video_path           = venc_srb_1
video_command_fifo   = /tmp/venc/c0/command.fifo@0

# Audio source
receive_audio        = 0
audio_path           = aenc_srb_1
audio_command_fifo   = /tmp/aenc/c0/command.fifo

# Storage management
reserved             = 1024   # MB to keep free; delete oldest files when full
cyclic_storage       = 1      # 1 = enable cyclic overwrite

# Advanced
avi_with_header  = 0      # write AVI header immediately on file creation
frame_rate_mode  = 0      # 0=VFR  1=CFR (MP4v2 only)
save_timestamp   = 0      # write frame timestamps to CSV
timestamp_path   = msi_record_timestamp.csv
```

&emsp;
#### msi_log_config.ini

```ini
[Log]
level                = warning  # console log level: debug / info / warning / error
file_level           = warning  # file log level:    debug / info / warning / error
max_size_mb          = 100      # total log directory size limit (0 = unlimited)
cleanup_interval_sec = 60       # how often (seconds) the cleanup thread runs
```

&emsp;
### 📌 Unix Domain Socket Protocol

`msi_record` listens on a Unix Domain Socket and accepts one client at a time. Any process can connect, send a fixed-size request, and receive a fixed-size response.

**Socket path**

| Launch | Socket path |
|--------|-------------|
| Without `-u` | `/tmp/msi_record/msi_record.sock` |
| With `-u cam0` | `/tmp/msi_record/cam0/msi_record.sock` |

&emsp;

**Request** — send `MSI_RECORD_SOCKET_REQ_T` (defined in [`msi_record.h`](./include/msi_record.h))

```c
typedef struct {
    uint32_t                request_id;  // caller-assigned ID; echoed back in the response for matching
    MSI_RECORD_SOCKET_CMD_E cmd;         // command to execute
} MSI_RECORD_SOCKET_REQ_T;
```

| `cmd` value | Meaning |
|-------------|---------|
| `0` `GET_STATUS` | Query the current recording status without changing it |
| `1` `PAUSED` | Pause recording (flushes buffered data to file first) |
| `2` `RESUME` | Resume a paused recording |
| `3` `SHUTDOWN` | Stop recording and terminate the process |

&emsp;

**Response** — receive `MSI_RECORD_SOCKET_RES_T` (defined in [`msi_record.h`](./include/msi_record.h))

```c
typedef struct {
    uint32_t                request_id;  // echoed from the request
    MSI_RECORD_SOCKET_CMD_E cmd;         // echoed from the request
    int                     result;      // 0 = success, -1 = failure
    MSI_RECORD_STATUS_E     status;      // current recorder status after executing the command
} MSI_RECORD_SOCKET_RES_T;
```

| `status` value | Meaning |
|----------------|---------|
| `0` `INITIALIZING` | Starting up |
| `1` `RECORDING` | Recording in progress |
| `2` `CYCLIC_STORAGE_RECORDING` | Storage full — deleting oldest files and continuing |
| `3` `PAUSE` | Paused |
| `4` `SHUTTING_DOWN` | Shutting down |
| `5` `ERROR` | Error |

&emsp;

**Flow**

```
Client                             msi_record
  │ ── connect ───────────────────────► │
  │ ── MSI_RECORD_SOCKET_REQ_T ───────► │  (fixed size, sent in one write)
  │ ◄── MSI_RECORD_SOCKET_RES_T ─────── │  (fixed size, sent after command completes)
  │ ── disconnect ───────────────────── │
```

> Use `request_id` to correlate responses when sending multiple commands on the same connection. The server echoes the same `request_id` back in every response.

&emsp;

**Example Code**

```c
#include <stdio.h>

#include "msi_record/include/msi_record.h"           /* MSI_RECORD_SOCKET_REQ_T, MSI_RECORD_SOCKET_RES_T, MSI_RECORD_SOCKET_CMD_E */
#include "msi_common/record/include/record_utils.h"  /* MSI_RECORD_STATUS_E, msi_record_status_to_str() */
#include "msi_common/socket/include/socket_utils.h"  /* msi_socket_client_connect(), msi_socket_send(), msi_socket_recv(), msi_socket_connection_close() */

int main(void) {
    /* 1. Connect to msi_record socket */
    int fd = msi_socket_client_connect("/tmp/msi_record/msi_record.sock");
    if (fd < 0) return 1;

    /* 2. Send request — pause recording */
    MSI_RECORD_SOCKET_REQ_T req = { .request_id = 1, .cmd = MSI_RECORD_SOCKET_CMD_PAUSED };
    if (msi_socket_send(fd, &req, sizeof(req)) < 0) {
        msi_socket_connection_close(fd);
        return 1;
    }

    /* 3. Receive response */
    MSI_RECORD_SOCKET_RES_T res = {0};
    if (msi_socket_recv(fd, &res, sizeof(res)) < 0) {
        msi_socket_connection_close(fd);
        return 1;
    }

    printf("result=%d  status=%s\n", res.result, msi_record_status_to_str(res.status));

    msi_socket_connection_close(fd);
    return 0;
}
```

> For a ready-to-use implementation, see `msi_common/socket/socket_utils.c` (`msi_socket_client_connect` / `msi_socket_send` / `msi_socket_recv`).

&emsp;
## 🕹️ msi_record_controller

A CLI tool for controlling a running `msi_record` instance over the Unix Domain Socket.

### 📌 How To Use

#### Command

```bash
msi_record_controller [-u <uid>] <command>
```

| Option | Description |
|--------|-------------|
| `-u <uid>` | Target a specific instance (must match the `-u` used when launching `msi_record`) |
| `-h` | Print usage |

| Command | Description |
|---------|-------------|
| `get_status` | Print the current recording status |
| `pause` | Pause recording (flushes buffered data to file first) |
| `resume` | Resume a paused recording |
| `shutdown` | Stop recording and terminate the `msi_record` process |

**Example:**
```bash
# Control the default instance
msi_record_controller get_status
msi_record_controller pause
msi_record_controller resume
msi_record_controller shutdown

# Control a named instance (launched with -u cam0)
msi_record_controller -u cam0 get_status
```

&emsp;
#### Socket path

| Launch | Socket path |
|--------|-------------|
| Without `-u` | `/tmp/msi_record/msi_record.sock` |
| With `-u cam0` | `/tmp/msi_record/cam0/msi_record.sock` |

#### Exit codes

| Code | Meaning |
|------|---------|
| `0` | Command succeeded |
| `1` | Connection error, send/recv error, or server returned failure |


<!--------------------------------------------->
<!-------        ‍🔀 Flow Chart          ------->
<!--------------------------------------------->
&emsp;
## <div align="center">‍🔀 Flow Chart</div>

```mermaid
graph TD
    Start([Start main]) --> ParseArgs[解析參數 getopt<br/>appUid / msiLogConfigPath / msiRecordConfigPath / useScm]
    ParseArgs --> InitLog[初始化 Log<br/>set_logs_app_name / set_logs_app_uid / init_logs_file]
    InitLog --> LoadConfig[載入設定檔<br/>load_config: msi_log_config + msi_record_config]
    LoadConfig --> ValidateConfig{validate_msi_record_config}
    ValidateConfig -- 失敗 --> ExitErr([Exit 1])
    ValidateConfig -- 成功 --> SetLogLevel[套用 Log Level<br/>set_log_level_from_string / start_log_cleanup_thread]
    SetLogLevel --> SetSignal[設定 Signal Handler<br/>SIGINT / SIGTERM / SIGHUP / SIGSEGV / SIGPIPE]
    SetSignal --> InitDMA[初始化 DMA<br/>init_dma / create_dma_1d_descriptor]
    InitDMA --> InitBuf[初始化 Double Buffer<br/>receivedArray / writingArray / memChunksArray]
    InitBuf --> InitReader[初始化 SRB / SCM Reader<br/>init_srb_reader / init_scm_reader]
    InitReader --> CreateThreads{建立執行緒 pthread_create}

    CreateThreads --> T_CHK[Checker Thread<br/>定時檢查儲存空間<br/>刪除最舊錄影檔]
    CreateThreads --> T_WRT[Writer Thread<br/>等待批次資料<br/>寫入 MP4 容器]
    CreateThreads --> T_VID[Video Receiver Thread<br/>接收 H.264/H.265/JPEG<br/>放入 Double Buffer]
    CreateThreads --> T_AUD[Audio Receiver Thread<br/>接收 AAC<br/>放入 Double Buffer]
    CreateThreads --> T_SCK[Socket Thread<br/>監聽 Unix Domain Socket<br/>派發控制命令]

    T_CHK --> Join
    T_WRT --> Join
    T_VID --> Join
    T_AUD --> Join
    T_SCK --> Join

    Join{pthread_join 等待所有執行緒結束} --> Cleanup[釋放資源<br/>SRB/SCM / DMA / MemPool / Log]
    Cleanup --> End([Exit 0])
```

&emsp;
### Checker Thread 詳細流程

```mermaid
graph TD
    CStart([Checker Thread 啟動]) --> CLoop[進入主迴圈]
    CLoop --> StorageCheck{msi_record_storage_is_full_by_percent<br/>recordPath 使用率 >= reservedPercent?}
    StorageCheck -- 是 --> DeleteOldest[msi_record_delete_oldest_files_by_percent<br/>刪除最舊的錄影檔直到空間充足]
    DeleteOldest --> Wait
    StorageCheck -- 否 --> Wait[pthread_cond_timedwait<br/>等待 STORAGE_CHECK_INTERVAL_SEC 秒<br/>或被 shutdown signal 提前喚醒]
    Wait --> RunningCheck{running == 1?}
    RunningCheck -- 是 --> CLoop
    RunningCheck -- 否 --> CEnd([Thread 退出])
```


&emsp;
### Writer Thread 詳細流程

```mermaid
graph TD
    WStart([Writer Thread 啟動]) --> InitMP4[MP4C_Init 初始化容器 handle]
    InitMP4 -- 失敗 --> WExit([Thread 退出])
    InitMP4 -- 成功 --> WLoop[進入主迴圈]

    WLoop --> Wait[writerPause=1<br/>pthread_cond_wait 等待批次通知]
    Wait --> Wakeup[收到通知 writingUsedSize > 0]
    Wakeup --> Flush[MP4C_FlushCache 刷新快取到磁碟]
    Flush --> ForLoop[遍歷 writingArray]

    ForLoop --> FileOpen{isRecordFileOpen?}
    FileOpen -- 否 --> WaitIDR{data_buf->bIsIDR?}
    WaitIDR -- 否 --> NextFrame[跳過 等下一幀]
    NextFrame --> ForLoop
    WaitIDR -- 是 --> CreateFile[create_and_open_new_record_file<br/>建立新 MP4 檔案]
    CreateFile -- 失敗 --> BreakBatch[放棄本批 等下次]
    CreateFile -- 成功 --> WriteFrame

    FileOpen -- 是 --> WriteFrame[MP4C_AddSample 寫入一幀]
    WriteFrame -- 失敗重試 --> WriteFrame
    WriteFrame -- 全部重試失敗 --> CloseErr[關閉檔案 放棄本批]
    WriteFrame -- 成功 --> SizeCheck{超過 maxFileBytes?}
    SizeCheck -- 是 --> BreakSize[提前結束迴圈]
    SizeCheck -- 否 --> ForLoop

    ForLoop -- 全部寫完 --> CheckRotate{達到輪替條件?<br/>duration / size / bForceSave}
    CheckRotate -- 否 --> Commit[MP4C_CommitData 更新索引]
    Commit --> WLoop
    CheckRotate -- 是 --> CloseFile[close_and_reset_record_file<br/>關閉並重置狀態]
    CloseFile --> WLoop
```


&emsp;
### Video Receiver Thread 詳細流程

```mermaid
graph TD
    VStart([Video Receiver Thread 啟動]) --> ReqConf[video_send_event NEED_CONF<br/>video_send_event NEED_INTRA<br/>video_send_event BITSTREAM_START]
    ReqConf --> VLoop[進入主迴圈]

    VLoop --> PauseCheck{msiRecordCmd == PAUSED?}
    PauseCheck -- 是 --> ReleaseBuf[video_release_buf / video_clear_buf<br/>videoPause=1<br/>pthread_cond_wait 等待 resume signal]
    ReleaseBuf --> Resumed[videoPause=0 繼續執行]
    Resumed --> VLoop

    PauseCheck -- 否 --> GetBuf[video_get_buf]
    GetBuf --> ResultCheck{回傳值}

    ResultCheck -- SRB_GET_RESULT_CONF --> CacheConf[更新 videoConfData<br/>緩存 SPS/PPS 供建檔使用]
    CacheConf --> VLoop

    ResultCheck -- SRB_GET_RESULT_DATA --> ConfReady{videoConfData != NULL?}
    ConfReady -- 是 --> AddSample[msi_record_add_sample<br/>寫入 Double Buffer]
    AddSample --> IDRCheck{bIsIDR 且達到 swap 條件?}
    IDRCheck -- 是 --> Swap[swap_and_signal_writer<br/>喚醒 Writer Thread]
    IDRCheck -- 否 --> VLoop
    Swap --> VLoop
    ConfReady -- 否 --> ReqConfAgain[video_send_event NEED_CONF<br/>video_send_event NEED_INTRA]
    ReqConfAgain --> VLoop

    ResultCheck -- FAIL --> WarnLog[印 warning log]
    WarnLog --> VLoop

    VLoop -- running=0 --> VExit[video_send_event BITSTREAM_STOP<br/>video_release_buf]
    VExit --> VEnd([Thread 退出])
```

&emsp;
### Pause / Resume 流程

```mermaid
sequenceDiagram
    participant S as Socket Client Thread
    participant V as Video Receiver
    participant A as Audio Receiver
    participant W as Writer Thread

    S->>V: Step 1: wakeup_srb_reader
    S->>A: Step 1: wakeup_srb_reader
    V-->>S: Step 2: videoPause=1
    A-->>S: Step 3: audioPause=1
    S->>S: Step 4: 等待 bInWritingStage=0
    S->>W: Step 5: swap_and_signal_writer (flush 剩餘資料)
    W-->>S: Step 5: bInWritingStage=0
    W-->>S: Step 6: writerPause=1
    S->>S: Step 7: close_and_reset_record_file

    Note over S,W: Paused

    S->>V: Resume: pthread_cond_signal
    S->>A: Resume: pthread_cond_signal
    S->>W: Resume: forceSwapOnNextIDR=1
    Note over W: 收到第一個 IDR 後立刻 swap 建立新檔
```
