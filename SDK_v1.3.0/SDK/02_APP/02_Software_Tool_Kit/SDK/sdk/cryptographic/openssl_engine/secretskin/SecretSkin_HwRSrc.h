#ifndef __SECRET_SKIN_HARDWARE_RESOURCE__
#define __SECRET_SKIN_HARDWARE_RESOURCE__

#include <unistd.h>
#include <string.h>
#include <sys/syscall.h>
#include <datacrypto/data_crypto.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __NR_gettid
#define gettid()                syscall(__NR_gettid)
#else
#define gettid()                getpid()
#endif

#ifdef _REENTRANT
#include <pthread.h>
#include <semaphore.h>

#define SSHwRSrc_Lock(ptHwRSrc)     pthread_mutex_lock(&((ptHwRSrc)->tMutex))
#define SSHwRSrc_Unlock(ptHwRSrc)   pthread_mutex_unlock(&((ptHwRSrc)->tMutex))
#define SSHWRSRC_MUTEX              pthread_mutex_t tMutex;
#else //  _REENTRANT
#define SSHwRSrc_Lock(ptHwRSrc)     0
#define SSHwRSrc_Unlock(ptHwRSrc)   0
#define SSHWRSRC_MUTEX
#endif //  _REENTRANT

typedef struct secretskin_hardware_resource {
    void *phDCEObj;
    unsigned char   *pbyKeyVirt;
    unsigned char   *pbyIVVirt;
    unsigned char   *pbyInTextVirt;
    unsigned char   *pbyOutTextVirt;
    sem_t           *ptSem;
    SSHWRSRC_MUTEX
} TSSHwRSrc;

typedef struct secretskin_hardware_resource_initial_options {
    unsigned int        dwKeySz;
    unsigned int        dwIVSz;
    unsigned int        dwInTextSz;
    unsigned int        dwOutTextSz;
} TSSHwRSrcInitOpts;

unsigned int SSHwRSrc_initial(TSSHwRSrc **pptHwRsrc, TSSHwRSrcInitOpts *ptInitOpts);
unsigned int SSHwRSrc_Release(TSSHwRSrc **pptHwRsrc);

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_HARDWARE_RESOURCE__
