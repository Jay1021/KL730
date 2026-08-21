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
 * StructPool.h
 *
 * \brief
 * Struct Pool header file
 * StructPool creates and maitains at most @iPoolMaxSz Struct(s) with
 * @iStructSz for you.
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

#ifndef __STRUCT_POOL_H__
#define __STRUCT_POOL_H__

#ifdef __cplusplus
extern "C" {
#endif

//#define _REENTRANT

#define STRUCT_POOL_VERSION MAKEFOURCC(1, 0, 0, 1)

typedef struct sturct_pool_initial_options
{
    int     iStructSz;
    int     iPoolMaxSz;
    int     iPoolInitSz;    // must larger than 0, and less than iPoolMaxSz
    int     iByteAlign;     // on ARM, set to 4
} TStructPoolInitOpts;

unsigned int StructPool_Initial(void** pphPool, TStructPoolInitOpts *ptInitOpts);
unsigned int StructPool_Release(void** pphPool);
void *StructPool_GetOne(void* phPool);
void StructPool_RecycleOne(void* phPool, void *pvStruct);

#ifdef __cplusplus
}
#endif

#endif // __STRUCT_POOL_H__
