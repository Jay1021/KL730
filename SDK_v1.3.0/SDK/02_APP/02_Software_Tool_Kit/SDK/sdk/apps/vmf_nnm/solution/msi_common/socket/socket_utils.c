//
// Created by meimei on 2026/4/23.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#include "include/socket_utils.h"
#include "../log/include/log.h"


static char _socketSockPath[108] = {0};

/**
 * 建立 Unix Domain Socket server，bind 並 listen。
 * 路徑由 dir + name 組合（{dir}/{name}），內部自動建立目錄與儲存路徑。
 * 若 socket 檔已存在，會先 unlink 清除再重新 bind。
 *
 * @param dir   socket 檔所在目錄（例如 "/tmp/msi_record"）
 * @param name        socket 名稱（例如 "msi_record"，自動補上 .sock 副檔名）
 * @param maxClients  最大同時排隊連線數（傳入 0 使用預設值 8）
 * @return            serverSocketId（>= 0）；失敗回傳 -1
 */
int msi_socket_server_create(const char *dir, const char *name, int maxClients) {
    int serverSocketId = -1;

    if (!dir || !name) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "msi_socket_server_create: dir or name is NULL, cannot create socket server\n");
        goto RETURN;
    }

    /* 組合完整路徑並儲存於內部變數（呼叫端無須自行管理路徑） */
    snprintf(_socketSockPath, sizeof(_socketSockPath), "%s/%s.sock", dir, name);

    /* 自動建立 socket 檔所在的目錄（若不存在）*/
    char mkdirCmd[300];
    snprintf(mkdirCmd, sizeof(mkdirCmd), "mkdir -p %s", dir);
    system(mkdirCmd);

    /* 建立 Unix Domain Socket（本機通訊，不走網路） */
    serverSocketId = socket(AF_UNIX, SOCK_STREAM, 0);
    if (serverSocketId < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to create Unix Domain Socket for %s: %s\n", _socketSockPath, strerror(errno));
        goto RETURN;
    }

    /* 清除殘留的舊 socket 檔，避免 bind 時因檔案已存在而失敗 */
    unlink(_socketSockPath);

    /* 設定 socket 位址，將 serverSocketId 綁定到指定路徑 */
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", _socketSockPath);

    if (bind(serverSocketId, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to bind socket to %s: %s\n", _socketSockPath, strerror(errno));
        close(serverSocketId);
        serverSocketId = -1;
        goto RETURN;
    }

    /* 開始監聽，最多允許 maxClients 個連線排隊等待 */
    if (listen(serverSocketId, maxClients > 0 ? maxClients : 1) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to listen on %s (maxClients=%d): %s\n", _socketSockPath, maxClients, strerror(errno));
        close(serverSocketId);
        unlink(_socketSockPath);
        serverSocketId = -1;
        goto RETURN;
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket server listening on %s (serverSocketId=%d, maxClients=%d)\n", _socketSockPath, serverSocketId, maxClients);

    RETURN:
    return serverSocketId;
}

/**
 * 等待並接受一個 client 連線（blocking）。
 * EINTR 會靜默忽略並回傳 -1，讓呼叫端自行決定是否重試。
 *
 * @param serverSocketId  由 msi_socket_server_create() 取得的 serverSocketId
 * @return                client socketId（>= 0）；失敗回傳 -1
 */
int msi_socket_server_accept(int serverSocketId) {
    const int clientSocketId = accept(serverSocketId, NULL, NULL);
    if (clientSocketId < 0) {
        if (errno != EINTR)
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "accept() failed: %s\n", strerror(errno));
        return -1;
    }
    return clientSocketId;
}

/**
 * 通知 socket server 停止接受連線，讓阻塞中的 accept() 立即返回。
 * 適合在 signal handler 中呼叫；不關閉 serverSocketId，
 * 讓 socket thread 自行呼叫 msi_socket_server_close 進行清理。
 *
 * @param serverSocketId  serverSocketId
 */
void msi_socket_server_shutdown(int serverSocketId) {
    if (serverSocketId >= 0) shutdown(serverSocketId, SHUT_RDWR);
}

/**
 * 關閉 serverSocketId 並刪除 socket 檔案（路徑由內部儲存）。
 * 由 socket thread 在退出前呼叫。
 *
 * @param serverSocketId  serverSocketId
 */
void msi_socket_server_close(int serverSocketId) {
    if (serverSocketId >= 0) close(serverSocketId);
    if (_socketSockPath[0])  unlink(_socketSockPath);
}

/**
 * 連線到指定路徑的 Unix Domain Socket server（blocking）。
 *
 * @param path  socket 檔案路徑
 * @return      clientSocketId（>= 0）；失敗回傳 -1
 */
int msi_socket_client_connect(const char *path) {
    int clientSocketId = -1;

    if (!path) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "msi_socket_client_connect: path is NULL, cannot connect to server\n");
        goto RETURN;
    }

    clientSocketId = socket(AF_UNIX, SOCK_STREAM, 0);
    if (clientSocketId < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to create Unix Domain Socket for connecting to %s: %s\n", path, strerror(errno));
        goto RETURN;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

    if (connect(clientSocketId, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to connect to Unix Domain Socket server at %s: %s\n", path, strerror(errno));
        close(clientSocketId);
        clientSocketId = -1;
        goto RETURN;
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Connected to Unix Domain Socket server at %s (clientSocketId=%d)\n", path, clientSocketId);

    RETURN:
    return clientSocketId;
}

/**
 * 送出資料，確保全部寫完（處理 partial write）。
 * EINTR 會自動重試。
 *
 * @param socketId  socket fd（server 或 client 皆可）
 * @param data      要送出的資料
 * @param size      資料大小（bytes）
 * @return          0: 成功；-1: 失敗
 */
int msi_socket_send(int socketId, const void *data, size_t size) {
    const char *ptr = (const char *)data;
    size_t remaining = size;

    while (remaining > 0) {
        const ssize_t n = send(socketId, ptr, remaining, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "send() failed: %s\n", strerror(errno));
            return -1;
        }
        ptr       += n;
        remaining -= (size_t)n;
    }
    return 0;
}

/**
 * 接收資料，確保全部讀完（處理 partial read）。
 * EINTR 會自動重試；對端關閉連線時回傳 -1。
 *
 * @param socketId  socket fd（server 或 client 皆可）
 * @param buf       接收緩衝區
 * @param size      預期接收大小（bytes）
 * @return          0: 成功；-1: 失敗或連線已關閉
 */
int msi_socket_recv(int socketId, void *buf, size_t size) {
    char *ptr = (char *)buf;
    size_t remaining = size;

    while (remaining > 0) {
        const ssize_t n = read(socketId, ptr, remaining);
        if (n < 0) {
            if (errno == EINTR) continue;
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "read() failed: %s\n", strerror(errno));
            return -1;
        }
        if (n == 0) {
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "msi_socket_recv: connection closed by peer\n");
            return -1;
        }
        ptr       += n;
        remaining -= (size_t)n;
    }
    return 0;
}

/**
 * 關閉一條 socket 連線（client fd）。
 *
 * @param clientSocketId  client socket fd
 */
void msi_socket_connection_close(int clientSocketId) {
    if (clientSocketId >= 0) {
        close(clientSocketId);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket connection closed (clientSocketId=%d)\n", clientSocketId);
    }
}