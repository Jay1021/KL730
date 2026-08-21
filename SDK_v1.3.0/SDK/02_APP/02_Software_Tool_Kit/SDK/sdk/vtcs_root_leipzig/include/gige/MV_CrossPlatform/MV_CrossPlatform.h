
#ifndef _MV_CROSSPLATFORM_H_
#define _MV_CROSSPLATFORM_H_

#include "MV_CrossPlatformDefine.h"

// C
#ifdef __cplusplus
extern "C"
{
#endif

    /************************************************************************
     *      Mutex
     ************************************************************************/

    // Initialization
    void    MV_InitMutex(MV_Mutex * mutex);
    // Enter critical section
    void    MV_EnterMutex(MV_Mutex * mutex);
    // Leave critical section
    void    MV_LeaveMutex(MV_Mutex * mutex);
    // Destruction
    void    MV_DeleteMutex(MV_Mutex * mutex);



    /************************************************************************
     *      Condition
     ************************************************************************/

    // Initialization
    void    MV_InitCond(MV_Cond * cond);
    // Wait for condition with specified timeout, wait infinitely if timeoutMs is -1
    void    MV_TimedWaitCond(MV_Cond * cond, MV_Mutex * mutex, int32_t timeoutMs);
    // Signal to wake up conditional wait
    void    MV_SignalCond(MV_Cond * cond);
    // Destruction
    void    MV_DeleteCond(MV_Cond * cond);



    /************************************************************************
     *      Thread
     ************************************************************************/

    // Initialization
    void*   MV_CreateThread(MV_THREAD_ATTR* attr ,Thread_CallBack callbackFunc , void* pUser);
    // Wait for thread completion
    int     MV_WaitForThreadEnd(void* pThread);
    // Stop the thread
    int     MV_EndThread();
    // Destruction
    int     MV_DestroyThread(void* pThread);



    /************************************************************************
     *      Memory Management
     ************************************************************************/

    // Allocate memory with specified alignment
    void*   MV_Aligned_Malloc(unsigned int size , unsigned int alignment);
    // Free memory
    void    MV_Aligned_Free(void* memblock);

    // Reallocate memory
    int     MV_RellocBufferAdapt(unsigned char** ppBuf, unsigned int nDataLen, unsigned int* pnSize);



    /************************************************************************
     *      Timer Profiling / Debug Logs
     ************************************************************************/

    // Get current time
    void    MV_GetCurTime(char* strTime);
    // Print out debug info
    void    MV_PrintInfo(MV_PRINT_TYPE enType, char *szFormat, ...);
    // Dump debug info to file by file name
    void    MV_DumpLogBystr( char* pFile, char *fmt, ...);
    // Dump debug info to file by file pointer
    void    MV_DumpLogByfp( FILE* fp, char *fmt, ...);

    double  MV_GetMilliseconds();

    //const char* MV_CreateGUID();

#ifdef __cplusplus
}
#endif

/************************************************************************
 *      Mutex wrapper class
 ************************************************************************/
class CMVMutex
{
  public:
    CMVMutex()
    {
        MV_InitMutex(&m_Mutex);
    }
    ~CMVMutex()
    {
        MV_DeleteMutex(&m_Mutex);
    }
    void Lock()
    {
        MV_EnterMutex(&m_Mutex);
    }
    void Unlock()
    {
        MV_LeaveMutex(&m_Mutex);
    }

  private:
    MV_Mutex    m_Mutex;
};


/************************************************************************
 *      Condition wrapper class
 ************************************************************************/
class CMVCond
{
  public:
    CMVCond()
    {
        MV_InitMutex(&m_Mutex);
		MV_InitCond(&m_Cond);
    }
    ~CMVCond()
    {
        MV_DeleteCond(&m_Cond);
        MV_DeleteMutex(&m_Mutex);
    }
    void TimedWait(int32_t timeoutMs)
    {
        MV_TimedWaitCond(&m_Cond, &m_Mutex, timeoutMs);
    }
    void Signal()
    {
        MV_SignalCond(&m_Cond);
    }

  private:
    MV_Mutex    m_Mutex;
    MV_Cond	    m_Cond;
};


class CMVLock
{
  public:
    CMVLock(CMVMutex* pMutex = MV_NULL)
    {
        pMutex->Lock();
        m_pMutex = pMutex;
    }
    ~CMVLock()
    {
        m_pMutex->Unlock();
    }
  private:
    CMVMutex*   m_pMutex;
};

#endif //_MV_CROSSPLATFORM_H_
