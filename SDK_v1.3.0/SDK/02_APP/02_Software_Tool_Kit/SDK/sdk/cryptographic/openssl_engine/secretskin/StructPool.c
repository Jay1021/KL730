/*
 *******************************************************************************
 * $Header: $
 *
 *  Copyright (c) 2006-2010 VATICS Inc. All rights reserved.
 *
 *  +-----------------------------------------------------------------+
 *  | THIS SOFTWARE IS FURNISHED UNDER A LICENSE AND MAY ONLY BE USED |
 *  | AND COPIED IN ACCORDANCE WITH THE TERMS AND CONDITIONS OF SUCH  |
 *  | A LICENSE AND WITH THE INCLUSION OF THE THIS COPY RIGHT NOTICE. |
 *  | THIS SOFTWARE OR ANY OTHER COPIES OF THIS SOFTWARE MAY NOT BE   |
 *  | PROVIDED OR OTHERWISE MADE AVAILABLE TO ANY OTHER PERSON. THE   |
 *  | OWNERSHIP AND TITLE OF THIS SOFTWARE IS NOT TRANSFERRED.        |
 *  |                                                                 |
 *  | THE INFORMATION IN THIS SOFTWARE IS SUBJECT TO CHANGE WITHOUT   |
 *  | ANY PRIOR NOTICE AND SHOULD NOT BE CONSTRUED AS A COMMITMENT BY |
 *  | VATICS INC.                                                     |
 *  +-----------------------------------------------------------------+
 *
 * $History: $
 *
 *******************************************************************************
 */

/*!
 *******************************************************************************
 * Copyright 2006-2010 VATICS, Inc. All rights reserved.
 *
 * \file
 * StructPool.c
 *
 * \brief
 * Struct Pool implementation file
 *
 * \date
 * 2008/11/14
 *
 * \author
 * DJhow.Tu
 *
 *
 *******************************************************************************
 */

#include "StructPool.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef _REENTRANT
#include <pthread.h>

#define SP_MUTEX_INIT(ptMutex,ptAttr)   pthread_mutex_init(ptMutex,ptAttr)
#define SP_MUTEX_DESTROY(ptMutex)       pthread_mutex_destroy(ptMutex)
#define SP_MUTEX_LOCK(ptMutex)          pthread_mutex_lock(ptMutex)
#define SP_MUTEX_UNLOCK(ptMutex)        pthread_mutex_unlock(ptMutex)
#define SP_MUTEX                        pthread_mutex_t tMutex;
#else // _REENTRANT
#define SP_MUTEX_INIT(ptMutex,ptAttr)   0
#define SP_MUTEX_DESTROY(ptMutex)       0
#define SP_MUTEX_LOCK(ptMutex)          0
#define SP_MUTEX_UNLOCK(ptMutex)        0
#define SP_MUTEX
#endif // _REENTRANT

#define POOL_ELEMENT_PTNEXT(_Elmnt,_StructSz)   (*((void**)(((unsigned char*)(_Elmnt))+(_StructSz))))

typedef void*   PTPoolElmnt;

typedef struct user_data_pool TStructPool;
struct user_data_pool
{
    PTPoolElmnt     ptFreeList;
    PTPoolElmnt     ptUsedList;
    int             iStructSz;
    int             iPoolMaxSz;
    int             iPoolNowSz;
    SP_MUTEX
};

unsigned int StructPool_Release(void** phPool)
{
    TStructPool *ptPool;
    PTPoolElmnt ptElmnt;

    if ((phPool == NULL) || ((ptPool=*phPool) == NULL))
    {
        return (unsigned int)(-1);
    }

    while (ptPool->ptFreeList != NULL)
    {
        ptElmnt = ptPool->ptFreeList;
        ptPool->ptFreeList = POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
        free(ptElmnt);
    }

    while (ptPool->ptUsedList != NULL)
    {
        ptElmnt = ptPool->ptUsedList;
        ptPool->ptFreeList = POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
        free(ptElmnt);
    }

    SP_MUTEX_DESTROY(&ptPool->tMutex);

    free(ptPool);
    *phPool = NULL;

    return 0;
}

#define USERDATAPOOL_INIT_SIZE_DEFAULT      100
#define USERDATAPOOL_BYTE_ALIGN_DEFAULT     4
unsigned int StructPool_Initial(void** phPool, TStructPoolInitOpts *ptInitOpts)
{
    TStructPool *ptPool;
    PTPoolElmnt ptElmnt;
    int         iPoolInitSz=USERDATAPOOL_INIT_SIZE_DEFAULT;
    int         iByteAlign=USERDATAPOOL_BYTE_ALIGN_DEFAULT;
    int         i;
    int         iPadSz;

    if ((phPool == NULL) || (ptInitOpts == NULL) ||
            (ptInitOpts->iPoolMaxSz <= 0) || (ptInitOpts->iStructSz <= 0))
    {
        return (unsigned int)(-1);
    }

    if ((ptPool=(TStructPool *)calloc(1, sizeof(TStructPool))) == NULL)
    {
        printf("[%s:%s:%d] calloc fail!\n", __func__, __FILE__, __LINE__);
        return (unsigned int)(-1);
    }
    *phPool = ptPool;

    if (SP_MUTEX_INIT(&ptPool->tMutex, NULL) != 0)
    {
        printf("[%s:%s:%d] SP_MUTEX_INIT fail!\n", __func__, __FILE__, __LINE__);
        goto error_handle;
    }

    if (ptInitOpts->iByteAlign > 0)
    {
        iByteAlign = ptInitOpts->iByteAlign;
    }
    if ((iPadSz=iByteAlign-(ptInitOpts->iStructSz%iByteAlign)) == iByteAlign)
    {
        iPadSz = 0;
    }
    ptPool->iStructSz = ptInitOpts->iStructSz+iPadSz;

    if ((ptInitOpts->iPoolInitSz > 0) && (ptInitOpts->iPoolInitSz < ptInitOpts->iPoolMaxSz))
    {
        iPoolInitSz = ptInitOpts->iPoolInitSz;
    }
    if (iPoolInitSz > ptInitOpts->iPoolMaxSz)
    {
        iPoolInitSz = ptInitOpts->iPoolMaxSz;
    }
    ptPool->iPoolMaxSz = ptInitOpts->iPoolMaxSz;

    for (i=0; i < iPoolInitSz; ++i)
    {
        if ((ptElmnt=malloc(ptPool->iStructSz+sizeof(PTPoolElmnt))) == NULL)
        {
            printf("[%s:%s:%d] malloc fail!\n", __func__, __FILE__, __LINE__);
            goto error_handle;
        }

        POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz) = ptPool->ptFreeList;
        ptPool->ptFreeList = ptElmnt;
        ++ptPool->iPoolNowSz;
    }

    return 0;

error_handle:

    StructPool_Release(phPool);
    return (unsigned int)(-1);
}

void *StructPool_GetOne(void* hPool)
{
    TStructPool *ptPool=(TStructPool *)hPool;
    PTPoolElmnt ptElmnt;

    SP_MUTEX_LOCK(&ptPool->tMutex);
    if (ptPool->ptFreeList != NULL)
    {
        ptElmnt = ptPool->ptFreeList;
        ptPool->ptFreeList = POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
    }
    else if (ptPool->iPoolNowSz < ptPool->iPoolMaxSz)
    {
        if ((ptElmnt=malloc(ptPool->iStructSz+sizeof(PTPoolElmnt))) == NULL)
        {
            printf("[%s:%s:%d] malloc fail!\n", __func__, __FILE__, __LINE__);
            SP_MUTEX_UNLOCK(&ptPool->tMutex);
            return NULL;
        }
        ++ptPool->iPoolNowSz;
    }
    else
    {
        printf("[%s:%s:%d] StructPool is FULL!\n", __func__, __FILE__, __LINE__);
        SP_MUTEX_UNLOCK(&ptPool->tMutex);
        return NULL;
    }
    POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz) = ptPool->ptUsedList;
    ptPool->ptUsedList = ptElmnt;

    SP_MUTEX_UNLOCK(&ptPool->tMutex);
    return ptElmnt;
}

void StructPool_RecycleOne(void* hPool, void *pvStruct)
{
    TStructPool *ptPool=(TStructPool *)hPool;
    PTPoolElmnt ptElmnt, *pptElmnt;

    SP_MUTEX_LOCK(&ptPool->tMutex);
    ptElmnt = ptPool->ptUsedList;
    pptElmnt = &ptPool->ptUsedList;
    do
    {
        if (ptElmnt == pvStruct)
        {
            *pptElmnt = POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
            POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz) = ptPool->ptFreeList;
            ptPool->ptFreeList = ptElmnt;
            SP_MUTEX_UNLOCK(&ptPool->tMutex);
            return;
        }

        pptElmnt = &POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
        ptElmnt = POOL_ELEMENT_PTNEXT(ptElmnt, ptPool->iStructSz);
    } while (ptElmnt != NULL);

    SP_MUTEX_UNLOCK(&ptPool->tMutex);
    return;
}
