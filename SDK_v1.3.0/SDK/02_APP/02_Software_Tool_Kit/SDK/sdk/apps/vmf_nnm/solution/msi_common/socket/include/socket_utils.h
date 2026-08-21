//
// Created by meimei on 2026/4/23.
//

#ifndef SDK_MSI_SOCKET_UTILS_H
#define SDK_MSI_SOCKET_UTILS_H

#include <stddef.h>


/* ------------------------------------------------------------------ */
/*  Server                                                              */
/* ------------------------------------------------------------------ */

/**
 * 建立 Unix Domain Socket server，bind 並 listen。
 * 路徑由 dir + name 組合（{dir}/{name}），內部自動建立目錄與儲存路徑。
 * 若 socket 檔已存在，會先 unlink 清除再重新 bind。
 *
 * @param dir   socket 檔所在目錄（例如 "/tmp/msi_record"）
 * @param name        socket 名稱（例如 "msi_record"，自動補上 .sock 副檔名）
 * @param maxClients  最大同時排隊連線數（傳入 0 使用預設值 1）
 * @return            serverSocketId（>= 0）；失敗回傳 -1
 */
int msi_socket_server_create(const char *dir, const char *name, int maxClients);

/**
 * 等待並接受一個 client 連線（blocking）。
 * EINTR 會靜默忽略並回傳 -1，讓呼叫端自行決定是否重試。
 *
 * @param serverSocketId  由 msi_socket_server_create() 取得的 serverSocketId
 * @return                client socketId（>= 0）；失敗回傳 -1
 */
int msi_socket_server_accept(int serverSocketId);

/**
 * 通知 socket server 停止接受連線，讓阻塞中的 accept() 立即返回。
 * 適合在 signal handler 中呼叫；不關閉 serverSocketId，
 * 讓 socket thread 自行呼叫 msi_socket_server_close 進行清理。
 *
 * @param serverSocketId  serverSocketId
 */
void msi_socket_server_shutdown(int serverSocketId);

/**
 * 關閉 serverSocketId 並刪除 socket 檔案（路徑由內部儲存）。
 * 由 socket thread 在退出前呼叫。
 *
 * @param serverSocketId  serverSocketId
 */
void msi_socket_server_close(int serverSocketId);


/* ------------------------------------------------------------------ */
/*  Client                                                              */
/* ------------------------------------------------------------------ */

/**
 * 連線到指定路徑的 Unix Domain Socket server（blocking）。
 *
 * @param path  socket 檔案路徑
 * @return      clientSocketId（>= 0）；失敗回傳 -1
 */
int msi_socket_client_connect(const char *path);


/* ------------------------------------------------------------------ */
/*  Common                                                              */
/* ------------------------------------------------------------------ */

/**
 * 送出資料，確保全部寫完（處理 partial write）。
 * EINTR 會自動重試。
 *
 * @param socketId  socket fd（server 或 client 皆可）
 * @param data      要送出的資料
 * @param size      資料大小（bytes）
 * @return          0: 成功；-1: 失敗
 */
int msi_socket_send(int socketId, const void *data, size_t size);

/**
 * 接收資料，確保全部讀完（處理 partial read）。
 * EINTR 會自動重試；對端關閉連線時回傳 -1。
 *
 * @param socketId  socket fd（server 或 client 皆可）
 * @param buf       接收緩衝區
 * @param size      預期接收大小（bytes）
 * @return          0: 成功；-1: 失敗或連線已關閉
 */
int msi_socket_recv(int socketId, void *buf, size_t size);

/**
 * 關閉一條 client 連線。
 *
 * @param clientSocketId  client socket fd
 */
void msi_socket_connection_close(int clientSocketId);


#endif // SDK_MSI_SOCKET_UTILS_H