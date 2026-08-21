#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <pthread.h>
#include <sys/time.h>

//#include "ipc.h"
#include "vmf_nnm_inference_app.h"
#include "vmf_nnm_usbd_hal.h"
#include "vmf_nnm_ipc_cmd.h"

#include "vmf_nnm_fifoq_manager.h"
#include "kdp2_usb_companion.h"

#include "application_init.h"
#include "kp_struct.h"

// #define ENABLE_DBG_LOG

#ifdef ENABLE_DBG_LOG
#define dbg_log(__format__, ...) printf("[kp companion]"__format__, ##__VA_ARGS__)
#else
#define dbg_log(__format__, ...)
#endif

#define DEFUALT_RECV_BUF_SIZE       (20 * 1024) // 20 KB

static pthread_mutex_t _mutex_usb_connect = PTHREAD_MUTEX_INITIALIZER ;
static pthread_cond_t _cond_usb_connect;

enum {
    RECV_TYPE_INF_IMAGE = 1,
    RECV_TYPE_COMMAND = 2,
    RECV_TYPE_UNKNOWN = 3,
};

bool _blRecvRunning = true;
bool _blResultRunning = true;

static bool _do_reset_queue = false;
static bool _enable_inf_droppable = false;

void kdp2_usb_companion_usb_wakeup()
{
    pthread_cond_broadcast(&_cond_usb_connect);
}

void usb_link_status_callback(VMF_NNM_Usbd_Hal_Link_Status link_status_p)
{
    //TODO: useless?
    //USB connection is checked by "connected" variable
    switch (link_status_p) {
    case VMF_NNM_USBD_HAL_STATUS_DISCONNECTED:
        printf("USB is diconnected\n");
        break;
    case VMF_NNM_USBD_HAL_STATUS_CONFIGURED:
        printf("USB is connected\n");
        pthread_cond_broadcast(&_cond_usb_connect);
        break;
    }
    return;
}

bool usb_user_control_callback(VMF_NNM_Usbd_Hal_Setup_Packet_T *setup)
{
    bool bRet = false;

    if(setup->bRequestType != 0x40)
    {
        dbg_log("Not a PLUS control cmd \n");

        dbg_log("bRequestType = 0x%x\n", setup->bRequestType);
        dbg_log("bRequest     = 0x%x\n", setup->bRequest);
        dbg_log("wValue       = 0x%x(%d)\n", setup->wValue, setup->wValue);
        dbg_log("wIndex       = 0x%x\n", setup->wIndex);
        dbg_log("wLength      = %d\n", setup->wLength);
        dbg_log("\n");

        return bRet;
    }

    switch (setup->bRequest) {
    case KDP2_CONTROL_REBOOT:
        //TODO: should release hardware resource by thread handling ...
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do reboot");

        kill(getpid(),SIGTERM);
        sleep(1);

        //exit(0);
        break;
    case KDP2_CONTROL_SHUTDOWN:
        //TODO
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do shutdown");
        //power_manager_shutdown();
        break;
    case KDP2_CONTROL_FIFOQ_RESET: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do fifoq reset");

        if (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated()) {
            _do_reset_queue = true;

            // also reset any inf defaults
            _enable_inf_droppable = false;

            // FIXME: the VMF_NNM_Usbd_Hal_Terminate_Endpoint does not terminate endpoint actually, need to try another way to fix it.
            VMF_NNM_Usbd_Hal_Terminate_Endpoint(VMF_NNM_USB_ENDPOINT_DATA_OUT);
        }

        bRet = true;
        break;
    }
    case KDP2_CONTROL_FIFOQ_CONFIGURE: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do fifoq configure");

        if (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated())
            break; // already inited

        uint16_t arg1_image = setup->wValue;
        uint16_t arg2_result = setup->wIndex;

        uint32_t image_count = (arg1_image & 0x7) + 1;                         // lower 3 bits for number of image, 1~8
        uint32_t image_size = (10 * 1024) * (uint32_t)((arg1_image >> 3) + 1); // higher 13 bits for image buffer size in 10KB, 10KB~80MB

        uint32_t result_count = (arg2_result & 0x7) + 1;                         // lower 3 bits for number of image, 1~8
        uint32_t result_size = (10 * 1024) * (uint32_t)((arg2_result >> 3) + 1); // higher 13 bits for image buffer size in 10KB, 10KB~80MB

        bRet = (KP_SUCCESS == VMF_NNM_Fifoq_Manager_Allocate_Buffer(image_count, image_size, result_count, result_size));

        break;
    }
    case KDP2_CONTROL_FIFOQ_ADD_BUFFER: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do fifoq increase buffer count");

        if (false == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated())
            break; // not inited

        uint16_t image_count = setup->wValue;
        uint16_t result_count = setup->wIndex;

        bRet = (KP_SUCCESS == VMF_NNM_Fifoq_Manager_Add_Buffer(image_count, result_count));
        break;
    }
    case KDP2_CONTROL_FIFOQ_ENABLE_DROPPABLE: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do fifoq enable droppable");

        _enable_inf_droppable = (setup->wValue == 1);
        bRet = true;
        break;
    }
    case KDP2_CONTROL_DDR_HEAP_BOUNDARY_ADJUST: {
        //TODO
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do DDR help boundary adjust - NOT support");

        //uint32_t arg1 = (uint32_t)setup->wValue;
        //uint32_t arg2 = (uint32_t)setup->wIndex;
        //uint32_t boundary_addr = (arg1 << 16) | arg2;

        //bRet = (0 == kmdw_ddr_set_ddr_boundary(boundary_addr));

        break;
    }
    case KDP2_CONTROL_REBOOT_SYSTEM: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do entire system reboot");
        system("reboot");
        break;
    }
    default:
        bRet = false;
        break;
    }

    return bRet;
}

void *kdp2_usb_companion_image_thread(void *arg)
{
    (void)arg;

    dbg_log("[%s] starting ..\n", __FUNCTION__);
    uint32_t temp_cmd_buffer_size = DEFUALT_RECV_BUF_SIZE;
    uintptr_t temp_cmd_buffer = (uintptr_t)malloc(temp_cmd_buffer_size);
    struct timespec timeout;
    int wait_sts = 0;
    pthread_condattr_t _cond_attr = {0};

    pthread_condattr_init(&_cond_attr);
    pthread_condattr_setclock(&_cond_attr, CLOCK_MONOTONIC);
    pthread_cond_init(&_cond_usb_connect, &_cond_attr);
// WAIT_FOR_CONNECTION:
    pthread_mutex_lock(&_mutex_usb_connect);
    clock_gettime(CLOCK_MONOTONIC, &timeout);
    timeout.tv_sec += 5 * 60;
    wait_sts = pthread_cond_timedwait(&_cond_usb_connect, &_mutex_usb_connect, &timeout);
    pthread_mutex_unlock(&_mutex_usb_connect);

    if (0 != wait_sts) {
        // TODO: Reboot
    } else if (false == _blRecvRunning) {
        free((void *)temp_cmd_buffer);
        return NULL;
    }

    // run infinitely
    while (true == _blRecvRunning) {
        uintptr_t buf_addr; // contains a inference image or a command
        uintptr_t phy_buf_addr = 0; // contains a inference image or a command
        int buf_size;      // buffer size should bigger than inference image size
        int sts = 0;

        // take a free buffer to receive a inf image or a command
        if (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated()) {
            sts = VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer(&buf_addr, &phy_buf_addr, &buf_size, -1, _enable_inf_droppable);

            if (KP_FW_FIFOQ_ACCESS_FAILED_125 == sts) {
                continue;
            } else if (0 != sts) {
                goto FUNC_OUT;
            } else if (0 == buf_addr) {
                continue;
            }
        } else {
            buf_addr = temp_cmd_buffer;
            buf_size = temp_cmd_buffer_size;
            dbg_log("[%s] got system reserve buffer: %p size %d\n", __FUNCTION__, (void*)buf_addr, buf_size);
        }

        dbg_log("[%s] free queue --> buf %psize %d\n", __FUNCTION__, (void*)buf_addr, buf_size);

        uint32_t total_recv_len = 0;
        uint32_t total_wanted_len = 0;
        int recv_type = RECV_TYPE_UNKNOWN;
        uint32_t total_image_count = 0;
        uint32_t image_index = 0;

        // loop done when receiving size-matched data
        while (true == _blRecvRunning)
        {
            uint32_t txLen = buf_size - total_recv_len;
            VMF_NNM_Usbd_Hal_Status usb_sts = VMF_NNM_Usbd_Hal_Bulk_Receive(VMF_NNM_USB_ENDPOINT_DATA_OUT, (uint32_t *)(buf_addr + total_recv_len), &txLen, 0);

            if (usb_sts != VMF_NNM_USBD_HAL_STATUS_OK) // KDRV_STATUS_USBD_TRANSFER_TERMINATED or KDRV_STATUS_USBD_TRANSFER_DISCONNECTED
            {
                dbg_log("[%s] bulk receive is terminated, sts %d\n", __FUNCTION__, usb_sts);

            //     if(kmdw_usbd_hal_get_link_status() == VMF_NNM_USBD_HAL_STATUS_DISCONNECTED){
            //         VMF_NNM_Fifoq_Manager_Clean_Queues();
            //         recv_type = RECV_TYPE_UNKNOWN;
            //         goto WAIT_FOR_CONNECTION;
            //     }

                // guess this is good time to clear/reset queue
                if (_do_reset_queue)
                {
                    dbg_log("[%s] do reset fifo queue !!!\n", __FUNCTION__);

                    _do_reset_queue = false;

                    // abandon all unprocessed data
                    VMF_NNM_Fifoq_Manager_Clean_Queues();

                    // sending endpoint may still hold a buffer, terminate it
                    VMF_NNM_Usbd_Hal_Terminate_Endpoint(VMF_NNM_USB_ENDPOINT_DATA_IN);

                    recv_type = RECV_TYPE_UNKNOWN;

                    break;
                }
            }

            if (total_recv_len == 0) // buffer should begin with header stamp 'magic_type'
            {
                kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)buf_addr;

                if (header_stamp->magic_type == KDP2_MAGIC_TYPE_INFERENCE) {
                    recv_type = RECV_TYPE_INF_IMAGE; // indicate this buffer contains inf image
                    total_wanted_len = header_stamp->total_size;
                    total_image_count = header_stamp->total_image;
                    image_index = header_stamp->image_index;

                    if ((buf_addr == temp_cmd_buffer) && (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated())) {
                        if (KP_SUCCESS != VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer(&buf_addr, &phy_buf_addr, &buf_size, -1, _enable_inf_droppable)) {
                            goto FUNC_OUT;
                        } else if (0 == buf_addr) {
                            goto FUNC_OUT;
                        }

                        memcpy((void *)buf_addr, (void *)temp_cmd_buffer, txLen);
                        free((void *)temp_cmd_buffer);
                        temp_cmd_buffer = 0;
                        temp_cmd_buffer_size= 0;

                        dbg_log("[%s] swap data from system reserve buffer to fifoq buffer: %p\n", __FUNCTION__, (void*)buf_addr);
                    }

                    if (total_wanted_len > (uint32_t)buf_size) {
                        // FIXME, serious error, make host SW pending (timeout)
                        // reboot and configure bigger buffer !!!!
                        printf("[%s] error !! inf image size (%u) is bigger than buffer size (%d)\n", __FUNCTION__, total_wanted_len, buf_size);
                        goto FUNC_OUT; // a way to inform host SW ?
                    }
                } else {
                    recv_type = RECV_TYPE_COMMAND; // indicate this buffer contains a command (if no failuire)
                    total_wanted_len = txLen;      // assume this is a command (or not if failure)
                }
            } else {
                // extra check for inference image data
                kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)(buf_addr + total_recv_len);

                if (header_stamp->magic_type == KDP2_MAGIC_TYPE_COMMAND) {
                    // this should not happen
                    printf("[%s] error !! receiving inf image corrupted ! start over.\n", __FUNCTION__);
                    recv_type = RECV_TYPE_UNKNOWN;
                    break;
                }
            }

            total_recv_len += txLen;

            dbg_log("[%s] host -- usb --> buf %p len %d (total %d)\n", __FUNCTION__, (void*)buf_addr, txLen, total_recv_len);

            if (total_recv_len == total_wanted_len)
                break; // recv done
            else if (total_recv_len > total_wanted_len) {
                printf("[%s] warning !! actual received size (%d) is bigger than expected size (%d)\n", __FUNCTION__, total_recv_len, total_wanted_len);
                break;
            }
        }

        if (recv_type == RECV_TYPE_INF_IMAGE) {
            dbg_log("[%s] buf %p -- > inference queue\n", __FUNCTION__, (void*)buf_addr);
            VMF_NNM_Fifoq_Manager_Image_Enqueue(total_image_count, image_index, buf_addr, phy_buf_addr, buf_size, 0, false);
        } else if (recv_type == RECV_TYPE_COMMAND) {
            dbg_log("[%s] buf %p -- > command handler\n", __FUNCTION__, (void*)buf_addr);

            if( KDP2_CONTROL_REBOOT == VMF_NNM_Handle_Plus_Command(buf_addr)) {
                dbg_log("stop command, _blRecvRunning = false \n");
                _blRecvRunning = false;
            }

            // as the buffer is not put into inference queue, return it back to free buffer queue

            if (temp_cmd_buffer != buf_addr)
                VMF_NNM_Fifoq_Manager_Image_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, 0);
        } else {
            // invalid data !! ignore it !
            dbg_log("[%s] XXXXXX buf %p -- > free buffer queue\n", __FUNCTION__, (void*)buf_addr);

            if (temp_cmd_buffer != buf_addr)
                VMF_NNM_Fifoq_Manager_Image_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, 0);
        }
    }

FUNC_OUT:

    pthread_condattr_destroy(&_cond_attr);
    pthread_cond_destroy(&_cond_usb_connect);
    if((void*)temp_cmd_buffer)
        free((void*)temp_cmd_buffer);

    return NULL;
}

void *kdp2_usb_companion_result_thread(void *arg)
{
    (void)arg;

    bool blRunning_dbg = false;

    dbg_log("[%s] starting ..\n", __FUNCTION__);

    while (true == _blResultRunning) {
        uintptr_t buf_addr;
        uintptr_t phy_buf_addr;
        int buf_size;

        // get result data from queue blocking wait
        int ret = VMF_NNM_Fifoq_Manager_Result_Dequeue(&buf_addr, &phy_buf_addr, &buf_size, -1);

        if (KP_FW_FIFOQ_ACCESS_FAILED_125 == ret) {
            continue;
        } else if (KP_SUCCESS != ret) {
            return NULL;
        }

        kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)buf_addr;

        dbg_log("[%s] buf %p len %d -- usb --> host\n", __FUNCTION__, (void*)buf_addr, header_stamp->total_size);

        // kp inference debug code
        if (blRunning_dbg && ((KDP2_MAGIC_TYPE_CHECKPOINT_DATA != header_stamp->magic_type) &&
                              (KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2 != header_stamp->magic_type))) {
            // send a signal notify the end of dbg process
            kp_inference_header_stamp_t dbg_ending;
            dbg_ending.magic_type = KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2;
            dbg_ending.total_size = sizeof(kp_inference_header_stamp_t);
            dbg_ending.job_id = 0;
            dbg_ending.status_code = KP_SUCCESS;
            VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)&dbg_ending, dbg_ending.total_size, 0);
            blRunning_dbg = false;
        }

        // send result to the host, blocking wait
        VMF_NNM_Usbd_Hal_Status usb_sts = VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)buf_addr, header_stamp->total_size, 0);

        if (usb_sts != VMF_NNM_USBD_HAL_STATUS_OK) // KDRV_STATUS_USBD_TRANSFER_TERMINATED or KDRV_STATUS_USBD_TRANSFER_DISCONNECTED
        {
            dbg_log("[%s] bulk send is terminated, sts %d\n", __FUNCTION__, usb_sts);
            if (false == _blResultRunning) {
                break;
            }
        }

        // kp inference debug code
        if ((KDP2_MAGIC_TYPE_CHECKPOINT_DATA == header_stamp->magic_type) ||
            (KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2 == header_stamp->magic_type)) {
            blRunning_dbg = true;
            header_stamp->status_code = 1; // to let ncpu go on
            continue;
        }

        // return free buf back to queue
        VMF_NNM_Fifoq_Manager_Result_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, -1);
    }

    return NULL;
}

/////////////////////////////////////////////////////////////////

#define KN_NUM_STRING_LEN 9  // include tail \0'
int kdp2_usb_companion_init(void)
{
    uint32_t kn_num = VMF_NNM_Get_Kn_Number();
    uint8_t ucKn_num_string[KN_NUM_STRING_LEN] = {0};
    uint16_t bcdDevice = KP_KDP2_FW_COMPANION_MODE_V2 | KP_KDP2_FW_LINUX_OS_V2;

    sprintf((char*)ucKn_num_string, "%08x", kn_num);

    // Check Usb Boot or Flash Boot
    int usb_boot = -1;
    int ret = VMF_NNM_Is_Usb_Boot_Mode(&usb_boot);
    if (KP_SUCCESS != ret) {
        printf("KDP2 get boot mode fail, %d...\n", ret);
        goto FUNC_OUT;
    }

    if (1 == usb_boot) {
        printf("KDP2 FW is running in usb-boot mode\n");
        bcdDevice |= KP_KDP2_FW_USB_TYPE_V2;
    } else if (0 == usb_boot) {
        printf("KDP2 FW is running in flash-boot mode\n");
        bcdDevice |= KP_KDP2_FW_FLASH_TYPE_V2;
    } else {
        /* something wrong in boot_config ... */
        ret = KP_FW_ERROR_INVALID_BOOT_CONFIG_119;
        goto FUNC_OUT;
    }

    //start USB driver and hook control transfer
    VMF_NNM_Usbd_Hal_Initialize(ucKn_num_string, bcdDevice, usb_link_status_callback, usb_user_control_callback);

    VMF_NNM_Usbd_Hal_Set_Enable(true);

FUNC_OUT:

    return ret;
}
