//
// Created by meimei on 2026/4/24.
//
// CLI tool for controlling a running msi_record process via Unix Domain Socket.
//
// Usage:
//   msi_record_controller -u <uid> start
//   msi_record_controller [-u <uid>] [-l] [-h] <get_status|pause|resume|shutdown>
//
// Options:
//   -u <uid>   Target a specific msi_record instance by UID (cam1 or cam2).
//              Socket path becomes: /tmp/msi_record/<uid>/msi_record.sock
//              Without -u:          /tmp/msi_record/msi_record.sock
//   -l         Loop mode: keep sending the same command every second until Ctrl+C.
//   -h         This help.
//
// Commands:
//   start        Launch msi_record by executing ./kp_firmware/msi_record/start_msi_record_{uid}.sh.
//                Requires -u <uid> (cam1 or cam2).
//   get_status   Print the current recording status without changing it.
//   pause        Pause recording.
//   resume       Resume a paused recording.
//   shutdown     Stop recording and terminate the msi_record process.
//
// Exit codes:
//   0  Success (server returned result=0)
//   1  Failure (connection error, send/recv error, or server returned result=-1)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#include "../include/msi_record.h"
#include "../../msi_common/log/include/log.h"
#include "../../msi_common/socket/include/socket_utils.h"
#include "../../msi_common/include/file_utils.h"


#define LOG_APP_NAME        "MSI_Record_Controller"
#define MSI_RECORD_SCRIPT_DIR  "./"

static volatile int running          = 1;
static int         msiRecordSocketId = -1;
static const char *msiRecordUid      = NULL;
static const char *msiRecordCmd      = NULL;
static uint32_t    msiRequestId      = 0;
static int         loopMode          = 0;  // -l：持續發送直到 Ctrl+C



/**
 * Signal handler：收到 SIGINT / SIGTERM 時設 running=0 並關閉 socket，
 * 讓阻塞中的 msi_socket_recv 立即返回以結束迴圈。
 */
static void signal_kill(int sig) {
    (void)sig;
    running = 0;
    msi_socket_connection_close(msiRecordSocketId);
    msiRecordSocketId = -1;
}


/**
 * 連線到 msi_record 的 Unix Domain Socket server。
 * 路徑依 uid 決定：有 uid → {dir}/{uid}/{name}.sock；無 uid → {dir}/{name}.sock。
 *
 * 結果寫入全域 msiRecordSocketId；失敗時 msiRecordSocketId 保持 -1。
 */
static void connect_to_msi_record() {
    char socketPath[300];
    if (msiRecordUid && msiRecordUid[0])
        snprintf(socketPath, sizeof(socketPath), "%s/%s/%s.sock", MSI_RECORD_SOCKET_DIR, msiRecordUid, MSI_RECORD_SOCKET_NAME);
    else
        snprintf(socketPath, sizeof(socketPath), "%s/%s.sock", MSI_RECORD_SOCKET_DIR, MSI_RECORD_SOCKET_NAME);

    msiRecordSocketId = msi_socket_client_connect(socketPath);
}


// MARK: - Command Functions
/*****************************************************************************/
/*                            Command Functions                              */
/*****************************************************************************/

/**
 * get_status_process - Query the current recording status from msi_record.
 *
 * Flow:
 *   1. Build a GET_STATUS request with an incrementing requestId.
 *   2. Send the request over the Unix Domain Socket.
 *   3. Receive responses until one whose requestId matches the sent request is received
 *      (stale responses from previous requests are silently skipped).
 *   4. Log the full response: result, status name/code, video info, and recorded duration.
 *   5. If loop mode is active, sleep 1 s and repeat; otherwise exit.
 *
 * Returns 0 on success, -1 on send/recv failure.
 */
static int get_status_process(void) {
    while (running) {
        /* Build and send GET_STATUS request */
        MSI_RECORD_SOCKET_REQ_T req = { .requestId = ++msiRequestId, .cmd = MSI_RECORD_SOCKET_CMD_GET_STATUS };
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Sending request id=%u, cmd=get_status (%d)\n", req.requestId, req.cmd);
        if (msi_socket_send(msiRecordSocketId, &req, sizeof(req)) < 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to send get_status command, closing connection\n");
            return -1;
        }

        /* Wait for the matching response (skip stale responses from previous requests) */
        MSI_RECORD_SOCKET_RES_T res = {0};
        while (1) {
            if (msi_socket_recv(msiRecordSocketId, &res, sizeof(res)) < 0) {
                if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive get_status response, closing connection\n");
                return -1;
            }
            if (res.requestId == req.requestId) break;
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "request id mismatch: sent=%u, got=%u, keep waiting...\n", req.requestId, res.requestId);
        }

        /* Log full response */
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Response: request id=%u, result=%s, status=%s (%d), info=[%ux%u %ufps recorded=%ums (%um%us)]\n",
                       res.requestId, res.result == 0 ? "OK" : "FAIL",
                       msi_record_status_to_str(res.status), res.status,
                       res.info.width, res.info.height, res.info.fps,
                       res.info.recordedMs, res.info.recordedMs / 60000, (res.info.recordedMs % 60000) / 1000);
        if (!loopMode) { running = 0; break; }
        sleep(1);
    }
    return 0;
}

/**
 * pause_process - Request msi_record to pause recording.
 *
 * Flow:
 *   1. Build a PAUSED request with an incrementing requestId.
 *   2. Send the request over the Unix Domain Socket.
 *   3. Receive responses until one whose requestId matches the sent request is received
 *      (stale responses from previous requests are silently skipped).
 *   4. Log the full response: result, status name/code, video info, and recorded duration.
 *   5. If loop mode is active, sleep 1 s and repeat; otherwise exit.
 *      (In loop mode, the command is re-sent each cycle to confirm the paused state persists.)
 *
 * Returns 0 on success, -1 on send/recv failure.
 */
static int pause_process(void) {
    /* Build and send PAUSE request */
    MSI_RECORD_SOCKET_REQ_T req = { .requestId = ++msiRequestId, .cmd = MSI_RECORD_SOCKET_CMD_PAUSED };
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Sending request id=%u, cmd=pause (%d)\n", req.requestId, req.cmd);
    if (msi_socket_send(msiRecordSocketId, &req, sizeof(req)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to send pause command, closing connection\n");
        return -1;
    }

    /* Wait for the matching Response (server received the command; status is likely PAUSING at this point) */
    MSI_RECORD_SOCKET_RES_T res = {0};
    while (1) {
        if (msi_socket_recv(msiRecordSocketId, &res, sizeof(res)) < 0) {
            if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive pause Response, closing connection\n");
            return -1;
        }
        if (res.requestId == req.requestId) break;
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "request id mismatch: sent=%u, got=%u, keep waiting...\n", req.requestId, res.requestId);
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Response: request id=%u, result=%s, status=%s (%d)\n",
                   res.requestId, res.result == 0 ? "OK" : "FAIL",
                   msi_record_status_to_str(res.status), res.status);

    /* Wait for server to broadcast status=PAUSE (requestId=0), confirming pause procedure is complete */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Waiting for PAUSE status broadcast from server...\n");
    while (running) {
        MSI_RECORD_SOCKET_RES_T broadcast = {0};
        if (msi_socket_recv(msiRecordSocketId, &broadcast, sizeof(broadcast)) < 0) {
            if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive PAUSE broadcast, closing connection\n");
            return -1;
        }
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Received broadcast: requestId=%u, status=%s (%d)\n",
                       broadcast.requestId, msi_record_status_to_str(broadcast.status), broadcast.status);
        if (broadcast.requestId == 0 && broadcast.status == MSI_RECORD_STATUS_PAUSE) break;
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Server confirmed PAUSE status. Pause complete.\n");
    return 0;
}

/**
 * resume_process - Request msi_record to resume a paused recording.
 *
 * Flow:
 *   1. Build a RESUME request with an incrementing requestId.
 *   2. Send the request over the Unix Domain Socket.
 *   3. Receive responses until one whose requestId matches the sent request is received
 *      (stale responses from previous requests are silently skipped).
 *   4. Log the full response: result, status name/code, video info, and recorded duration.
 *   5. If loop mode is active, sleep 1 s and repeat; otherwise exit.
 *      (In loop mode, the command is re-sent each cycle to confirm recording has resumed.)
 *
 * Returns 0 on success, -1 on send/recv failure.
 */
static int resume_process(void) {
    /* Build and send RESUME request */
    MSI_RECORD_SOCKET_REQ_T req = { .requestId = ++msiRequestId, .cmd = MSI_RECORD_SOCKET_CMD_RESUME };
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Sending request id=%u, cmd=resume (%d)\n", req.requestId, req.cmd);
    if (msi_socket_send(msiRecordSocketId, &req, sizeof(req)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to send resume command, closing connection\n");
        return -1;
    }

    /* Wait for the matching response (skip stale responses from previous requests) */
    MSI_RECORD_SOCKET_RES_T res = {0};
    while (1) {
        if (msi_socket_recv(msiRecordSocketId, &res, sizeof(res)) < 0) {
            if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive resume response, closing connection\n");
            return -1;
        }
        if (res.requestId == req.requestId) break;
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "request id mismatch: sent=%u, got=%u, keep waiting...\n", req.requestId, res.requestId);
    }

    /* Log full response */
    print_msi_logs(LL_INFO, __FILE__, __LINE__,
                   "Response: request id=%u, result=%s, status=%s (%d), info=[%ux%u %ufps recorded=%ums (%um%us)]\n",
                   res.requestId, res.result == 0 ? "OK" : "FAIL",
                   msi_record_status_to_str(res.status), res.status,
                   res.info.width, res.info.height, res.info.fps,
                   res.info.recordedMs, res.info.recordedMs / 60000, (res.info.recordedMs % 60000) / 1000);
    return 0;
}

/**
 * shutdown_process - Request msi_record to stop recording and terminate.
 *
 * Flow:
 *   1. Build a SHUTDOWN request with an incrementing requestId.
 *   2. Send the request over the Unix Domain Socket.
 *   3. Receive responses until one whose requestId matches the sent request is received
 *      (stale responses from previous requests are silently skipped).
 *   4. Log the full response: result, status name/code, video info, and recorded duration.
 *   5. If loop mode is active, sleep 1 s and repeat; otherwise exit.
 *      (In loop mode, the command is re-sent until the connection drops after msi_record exits.)
 *
 * Returns 0 on success, -1 on send/recv failure.
 */
static int shutdown_process(void) {
    /* Build and send SHUTDOWN request */
    MSI_RECORD_SOCKET_REQ_T req = { .requestId = ++msiRequestId, .cmd = MSI_RECORD_SOCKET_CMD_SHUTDOWN };
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Sending request id=%u, cmd=shutdown (%d)\n", req.requestId, req.cmd);
    if (msi_socket_send(msiRecordSocketId, &req, sizeof(req)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to send shutdown command, closing connection\n");
        return -1;
    }

    /* Wait for the matching response (skip stale responses from previous requests) */
    MSI_RECORD_SOCKET_RES_T res = {0};
    while (1) {
        if (msi_socket_recv(msiRecordSocketId, &res, sizeof(res)) < 0) {
            if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive shutdown response, closing connection\n");
            return -1;
        }
        if (res.requestId == req.requestId) break;
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "request id mismatch: sent=%u, got=%u, keep waiting...\n", req.requestId, res.requestId);
    }

    /* Log full response */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Response: request id=%u, result=%s, status=%s (%d), info=[%ux%u %ufps recorded=%ums (%um%us)]\n",
                   res.requestId, res.result == 0 ? "OK" : "FAIL",
                   msi_record_status_to_str(res.status), res.status,
                   res.info.width, res.info.height, res.info.fps,
                   res.info.recordedMs, res.info.recordedMs / 60000, (res.info.recordedMs % 60000) / 1000);

    /* Wait for server to broadcast status=SHUTDOWN_FINISH (requestId=0), confirming shutdown procedure is complete */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Waiting for SHUTDOWN_FINISH status broadcast from server...\n");
    while (running) {
        MSI_RECORD_SOCKET_RES_T broadcast = {0};
        if (msi_socket_recv(msiRecordSocketId, &broadcast, sizeof(broadcast)) < 0) {
            if (running) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to receive SHUTDOWN_FINISH broadcast, closing connection\n");
            return -1;
        }
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Received broadcast: requestId=%u, status=%s (%d)\n",
                       broadcast.requestId, msi_record_status_to_str(broadcast.status), broadcast.status);
        if (broadcast.requestId == 0 && broadcast.status == MSI_RECORD_STATUS_SHUTDOWN_FINISH) break;
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Server confirmed SHUTDOWN_FINISH status. Shutdown complete.\n");
    return 0;
}



/**
 * Print usage
 */
static void print_usage(const char *prog) {
    fprintf(stderr,
            "Usage:\n"
            "    %s -u <uid> start\n"
            "    %s [-u <uid>] [-l] [-h] <command>\n"
            "Options:\n"
            "    -u <uid>   Target a specific msi_record instance by UID (cam1 or cam2)\n"
            "    -l         Loop mode: keep sending get_status every second until Ctrl+C\n"
            "               (only supported for get_status; ignored for other commands)\n"
            "    -h         This help\n"
            "Commands:\n"
            "    start        Launch msi_record via ./kp_firmware/msi_record/start_msi_record_{uid}.sh\n"
            "                 Requires -u <uid>\n"
            "    get_status   Print the current recording status (supports -l for continuous polling)\n"
            "    pause        Pause recording\n"
            "    resume       Resume a paused recording\n"
            "    shutdown     Stop recording and terminate the msi_record process\n",
            prog, prog);
}


// MARK: - Main
/*****************************************************************************/
/*                               Main Function                               */
/*****************************************************************************/
int main(int argc, char *argv[]) {
    int opt;
    while ((opt = getopt(argc, argv, "u:lh")) != -1) {
        switch (opt) {
            case 'u':
                msiRecordUid = optarg;
                break;
            case 'l':
                loopMode = 1;
                break;
            case 'h':
            default:
                print_usage(argv[0]);
                goto EXIT;
        }
    }

    if (optind >= argc) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Command is required\n");
        print_usage(argv[0]);
        goto EXIT;
    }
    msiRecordCmd = argv[optind];

    /* Loop mode is only meaningful for get_status (continuous polling).
     * Other commands are one-shot operations; warn and disable loop mode if misused. */
    if (loopMode && strcmp(msiRecordCmd, "get_status") != 0) {
        print_msi_logs(LL_WARNING, __FILE__, __LINE__,
                       "Warning: -l (loop mode) is only supported for 'get_status'. Ignoring -l for command '%s'.\n",
                       msiRecordCmd);
        loopMode = 0;
    }

    /* start: fork a child process to execute the startup script for the given uid.
     * The parent returns immediately; the child runs msi_record in the background.
     * Script path: MSI_RECORD_SCRIPT_DIR/start_msi_record_{uid}.sh */
    if (strcmp(msiRecordCmd, "start") == 0) {
        /* -u <uid> is required to determine which startup script to run */
        if (!msiRecordUid || !msiRecordUid[0]) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "start command requires -u <uid>\n");
            print_usage(argv[0]);
            goto EXIT;
        }
        char scriptPath[256];
        snprintf(scriptPath, sizeof(scriptPath), "%s/start_msi_record_%s.sh", MSI_RECORD_SCRIPT_DIR, msiRecordUid);
        if (!file_exists(scriptPath)) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Script not found: %s\n", scriptPath);
            goto EXIT;
        }
        char shellCmd[300];
        snprintf(shellCmd, sizeof(shellCmd), "sh %s &", scriptPath);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Starting msi_record [uid=%s] via script: %s\n", msiRecordUid, scriptPath);
        if (system(shellCmd) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to launch script for msi_record [uid=%s], script=%s\n", msiRecordUid, scriptPath);
            goto EXIT;
        }
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "msi_record [uid=%s] launched successfully\n", msiRecordUid);
        goto EXIT;
    }

    // set log default settings
    set_logs_app_name(LOG_APP_NAME);
    set_logs_level(LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR);

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "==========          MSI Record Controller         ==========\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "UID: %s\n", msiRecordUid);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Command: %s\n", msiRecordCmd);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "============================================================\n");

    signal(SIGINT,  signal_kill);
    signal(SIGTERM, signal_kill);

    connect_to_msi_record();
    if (msiRecordSocketId < 0) goto EXIT;

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Connected. Entering command loop (Ctrl+C to exit)...\n");

    if      (strcmp(msiRecordCmd, "get_status") == 0) get_status_process();
    else if (strcmp(msiRecordCmd, "pause")      == 0) pause_process();
    else if (strcmp(msiRecordCmd, "resume")     == 0) resume_process();
    else if (strcmp(msiRecordCmd, "shutdown")   == 0) shutdown_process();
    else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Unknown command '%s'\n", msiRecordCmd);
        print_usage(argv[0]);
    }

    /***********************************************************/
    /**                        EXIT                           **/
    /***********************************************************/
    EXIT:
    msi_socket_connection_close(msiRecordSocketId);
    return 0;
}