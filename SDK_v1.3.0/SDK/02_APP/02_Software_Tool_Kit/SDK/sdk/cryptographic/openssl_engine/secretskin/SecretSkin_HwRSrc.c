#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#include "SecretSkin_HwRSrc.h"
#include <MemBroker/mem_broker.h>

#ifdef _REENTRANT
#define SSHwRSrc_Mutex_Init(ptHwRSrc,ptAttr)    pthread_mutex_init(&((ptHwRSrc)->tMutex),(ptAttr))
#define SSHwRSrc_Mutex_Destroy(ptHwRSrc)        pthread_mutex_destroy(&((ptHwRSrc)->tMutex))
#else //  _REENTRANT
#define SSHwRSrc_Mutex_Init(ptHwRSrc,ptAttr)    0
#define SSHwRSrc_Mutex_Destroy(ptHwRSrc)        0
#endif //  _REENTRANT
#define DCE_SEMAPHORE_NAME    "/dce_global_lock"
static pthread_mutex_t g_tPrivateMutex = PTHREAD_MUTEX_INITIALIZER;

int open_global_lock(TSSHwRSrc *ptHwRSrc)
{
    pthread_mutex_lock(&g_tPrivateMutex);
    if (NULL != ptHwRSrc->ptSem) {
        pthread_mutex_unlock(&g_tPrivateMutex);
        return 0;
    }

    //! Create new semaphore.
    ptHwRSrc->ptSem = sem_open(DCE_SEMAPHORE_NAME, O_RDWR | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR, 1);
    if (SEM_FAILED != ptHwRSrc->ptSem) {
        pthread_mutex_unlock(&g_tPrivateMutex);
        return 0;
    }

    //! The semaphore exists.
    ptHwRSrc->ptSem = sem_open(DCE_SEMAPHORE_NAME, O_RDWR, S_IRUSR | S_IWUSR, 1);
    if (SEM_FAILED != ptHwRSrc->ptSem) {
        pthread_mutex_unlock(&g_tPrivateMutex);
        return 0;
    }
    printf("sem_open error %d %s\n", errno, strerror(errno));

    pthread_mutex_unlock(&g_tPrivateMutex);
    return -1;
}

void close_global_lock(TSSHwRSrc *ptHwRSrc)
{
    pthread_mutex_lock(&g_tPrivateMutex);
    if (ptHwRSrc->ptSem) {
        sem_close(ptHwRSrc->ptSem);
        ptHwRSrc->ptSem = NULL;
        //! We can't unlink the name, otherwise the semaphore which is created after sem_unlink will be a distinct object.
        //! So we alway keep it in the system if we use it.
        //sem_unlink(DCE_SEMAPHORE_NAME);
    }
    pthread_mutex_unlock(&g_tPrivateMutex);
}

unsigned int SSHwRSrc_initial(TSSHwRSrc **pptHwRSrc, TSSHwRSrcInitOpts *ptInitOpts)
{
    TSSHwRSrc               *ptHwRSrc;
    unsigned int dwSize = 0;
    VMF_DCE_INITOPT_T tDceInit;

    if ((pptHwRSrc == NULL) || (ptInitOpts == NULL)) {
        printf("[%s:%s:%d] Wrong parameters!\n",
               __func__, __FILE__, __LINE__);
        return (unsigned int)(-1);
    }

    if ((ptHwRSrc = (TSSHwRSrc *)calloc(1, sizeof(TSSHwRSrc))) == NULL) {
        printf("[%s:%s:%d] calloc fail!\n",
               __func__, __FILE__, __LINE__);
        return (unsigned int)(-1);
    }
    *pptHwRSrc = ptHwRSrc;

    if (SSHwRSrc_Mutex_Init(ptHwRSrc, NULL) != 0) {
        printf("[%s:%s:%d] SSHwRSrc_Mutex_Init fail!\n",
               __func__, __FILE__, __LINE__);
        goto error_handle;
    }

    if (0 > open_global_lock(ptHwRSrc)) {
        printf("Unable to create semaphore.\n");
        SSHwRSrc_Mutex_Destroy(ptHwRSrc);
        goto error_handle;
    }

    // GetMemory for key buffer
    if (ptInitOpts->dwKeySz > 0) {
        dwSize = (ptInitOpts->dwKeySz < 128) ? 128 : ((ptInitOpts->dwKeySz+127) & 0xFFFFFF80);
        tDceInit.pbyKeyVirtBuff = ptHwRSrc->pbyKeyVirt = (unsigned char *)MemBroker_GetMemory(dwSize, VMF_ALIGN_TYPE_128_BYTE);
        if (NULL == ptHwRSrc->pbyKeyVirt) {
            printf("[%s:%s:%d] ptHwRSrc get memory fail!\n",
                   __func__, __FILE__, __LINE__);
            goto error_handle;
        }
        memset(ptHwRSrc->pbyKeyVirt, 0, dwSize);
    }

    // GetMemory for iv buffer
    if (ptInitOpts->dwIVSz > 0) {
        dwSize = (ptInitOpts->dwIVSz < 16) ? 16 : ((ptInitOpts->dwIVSz+15) & 0xFFFFFFF0);
        tDceInit.pbyInitVectorVirtBuff = ptHwRSrc->pbyIVVirt = (unsigned char *)MemBroker_GetMemory(dwSize, VMF_ALIGN_TYPE_16_BYTE);
        if (NULL == ptHwRSrc->pbyIVVirt) {
            printf("[%s:%s:%d] ptHwRSrc get memory fail!\n",
                   __func__, __FILE__, __LINE__);
            goto error_handle;
        }
        memset(ptHwRSrc->pbyKeyVirt, 0, dwSize);
    }

    // GetMemory for input buffer
    if (ptInitOpts->dwInTextSz > 0) {
        dwSize = (ptInitOpts->dwInTextSz < 128) ? 128 : ((ptInitOpts->dwInTextSz+127) & 0xFFFFFF80);
        tDceInit.pbyInputVirtBuff = ptHwRSrc->pbyInTextVirt = (unsigned char *)MemBroker_GetMemory(dwSize, VMF_ALIGN_TYPE_128_BYTE);
        if (NULL == ptHwRSrc->pbyInTextVirt) {
            printf("[%s:%s:%d] ptHwRSrc get memory fail!\n",
                   __func__, __FILE__, __LINE__);
            goto error_handle;
        }
        memset(ptHwRSrc->pbyInTextVirt, 0, dwSize);
    }

    // GetMemory for output buffer
    if (ptInitOpts->dwOutTextSz > 0) {
        dwSize = (ptInitOpts->dwOutTextSz < 128) ? 128 : ((ptInitOpts->dwOutTextSz+127) & 0xFFFFFF80);
        tDceInit.pbyOutputVirtBuff = ptHwRSrc->pbyOutTextVirt = (unsigned char *)MemBroker_GetMemory(dwSize, VMF_ALIGN_TYPE_128_BYTE);
        if (NULL == ptHwRSrc->pbyOutTextVirt) {
            printf("[%s:%s:%d] ptHwRSrc get memory fail!\n",
                   __func__, __FILE__, __LINE__);
            goto error_handle;
        }
    }
    ptHwRSrc->phDCEObj = VMF_DCE_Init(&tDceInit);
    if (NULL == ptHwRSrc->phDCEObj) {
        printf("[%s:%s:%d] VMF_DCE_Init fail!\n",
               __func__, __FILE__, __LINE__);
        goto error_handle;
    }
    return 0;

error_handle:

    SSHwRSrc_Release(pptHwRSrc);
    return (unsigned int )(-1);
}

unsigned int SSHwRSrc_Release(TSSHwRSrc **pptHwRSrc)
{
    TSSHwRSrc *ptHwRSrc;

    if ((pptHwRSrc == NULL) || ((ptHwRSrc=*pptHwRSrc) == NULL)) {
        printf("[%s:%s:%d] Wrong parameters!\n",
               __func__, __FILE__, __LINE__);
        return (unsigned int)(-1);
    }

    if (ptHwRSrc->phDCEObj != NULL) {
        VMF_DCE_Release(ptHwRSrc->phDCEObj);
    }


    if (ptHwRSrc->pbyOutTextVirt != NULL) {
        MemBroker_FreeMemory(ptHwRSrc->pbyOutTextVirt);
    }

    if (ptHwRSrc->pbyInTextVirt != NULL) {
        MemBroker_FreeMemory(ptHwRSrc->pbyInTextVirt);
    }

    if (ptHwRSrc->pbyIVVirt != NULL) {
        MemBroker_FreeMemory(ptHwRSrc->pbyIVVirt);
    }

    if (ptHwRSrc->pbyKeyVirt != NULL) {

        MemBroker_FreeMemory(ptHwRSrc->pbyKeyVirt);
    }

    SSHwRSrc_Mutex_Destroy(ptHwRSrc);
    close_global_lock(ptHwRSrc);
    free(ptHwRSrc);
    *pptHwRSrc = NULL;

    return 0;
}
