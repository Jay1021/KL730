//
// Created by meimei on 2026/4/8.
//

#ifndef SDK_MSI_RECORD_H
#define SDK_MSI_RECORD_H

#include <stdint.h>

#include "../config/include/msi_record_config_utils.h"
#include "../../msi_common/include/srb_reader_utils.h"
#include "../../msi_common/record/include/record_utils.h"  /* MAKEFOURCC, FOURCC_*, MSI_RECORD_CONTAINER_TYPE_E */


/****************************************************/
/**             Socket Path Defines               **/
/****************************************************/
#define MSI_RECORD_SOCKET_DIR  "/tmp/msi_record"
#define MSI_RECORD_SOCKET_NAME "msi_record"



/****************************************************/
/**           Recorder Command Enum                **/
/****************************************************/
typedef enum {
    MSI_RECORD_CMD_NONE         = 0,
    MSI_RECORD_CMD_PAUSED       = 1,
    MSI_RECORD_CMD_SHUTDOWN     = 2,
} MSI_RECORD_CMD_E;


/****************************************************/
/**         Socket Protocol — Command              **/
/****************************************************/
typedef enum {
    MSI_RECORD_SOCKET_CMD_NONE          = 0,  // 無對應指令（server 主動推送用）
    MSI_RECORD_SOCKET_CMD_GET_STATUS    = 1,  // 取得目前錄影狀態
    MSI_RECORD_SOCKET_CMD_PAUSED        = 2,  // 暫停錄影
    MSI_RECORD_SOCKET_CMD_RESUME        = 3,  // 恢復錄影
    MSI_RECORD_SOCKET_CMD_SHUTDOWN      = 4,  // 停止錄影並結束 app
} MSI_RECORD_SOCKET_CMD_E;


/****************************************************/
/**         Socket Protocol — Request              **/
/****************************************************/
typedef struct {
    uint32_t                requestId;  // client 自訂 ID，server echo 回去用於對應 response
    MSI_RECORD_SOCKET_CMD_E cmd;         // 指令
} MSI_RECORD_SOCKET_REQ_T;


/****************************************************/
/**         Socket Protocol — Record Info          **/
/****************************************************/
typedef struct {
    uint32_t width;        // 視訊寬度（pixel）；尚未收到 codec config 時為 0
    uint32_t height;       // 視訊高度（pixel）；尚未收到 codec config 時為 0
    uint32_t fps;          // 設定幀率（來自 config）
    uint32_t recordedMs;  // 當前檔案已錄製毫秒數；非錄影中時為 0
} MSI_RECORD_INFO_T;


/****************************************************/
/**         Socket Protocol — Response             **/
/****************************************************/
typedef struct {
    uint32_t                requestId;  // echo 自 REQ，讓 client 對應是哪個 request 的回應
    MSI_RECORD_SOCKET_CMD_E cmd;         // echo 自 REQ，讓 client 確認回應的指令類型
    int                     result;      // 0: 成功；-1: 失敗
    MSI_RECORD_STATUS_E     status;      // 執行指令後的當前狀態
    MSI_RECORD_INFO_T       info;        // 錄影資訊（resolution / fps / 已錄秒數）
} MSI_RECORD_SOCKET_RES_T;


/****************************************************/
/**      Data Buffer（單筆 bitstream 資料描述子）  **/
/****************************************************/
typedef struct {
    unsigned int  dwDataType;           // Codec FourCC（H264 / H265 / G711 …）
    unsigned int  dwSec;                // Frame 時間戳（秒）
    unsigned int  dwUSec;               // Frame 時間戳（微秒）
    unsigned int  iPayloadLen;          // Bitstream payload 大小（bytes）
    unsigned int  dwTrackID;            // 0 = 視訊軌，1 = 音訊軌
    unsigned int  bIsIDR;               // 1 = 關鍵幀（IDR / I-frame）
    unsigned int  chunk_flags;          // chunk flags（AVIC_NONE / AVIC_KEYFRAME）；AVI 完整使用，MP4/TS 僅用作 keyframe 判斷
    unsigned char *chunk_data;          // 已分配緩衝：[8-byte AVI chunk header] + [payload]；MP4/TS 使用時跳過前 8 bytes（chunk_data + 8）
    unsigned int  chunk_size;           // 分配大小 = iPayloadLen + 8
} MSI_RECORD_DATA_BUF_T;

#endif //SDK_MSI_RECORD_H