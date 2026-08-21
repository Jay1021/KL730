/*
 *******************************************************************************
 *  Copyright (c) 2010-2022 VATICS(KNERON) Inc. All rights reserved.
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
 *  | VATICS(KNERON) INC.                                             |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */
#ifndef __COMM_VMF_LOG_H__
#define __COMM_VMF_LOG_H__
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMF_DML_ERROR		0x01
#define VMF_DML_WARNING	0x02
#define VMF_DML_INFO		0x04
#define VMF_DML_DEBUG		0x08
#define VMF_DML_TRACE		0x10
#define VMF_DML_PROFILE		0x20
#define VMF_DML_PROFILE2	0x40
#define VMF_DML_PROFILE_HW      0x80
#define DEFAULT_DEBUG_MESSAGE_LEVEL	0x0F	

extern int vmfDebugMessageLevel;

void VMF_SetDebugMessageLevel(int level);

#define LogMsg(HEAD, TYPE, TAG, FMT, ...) \
do { \
	if (!(vmfDebugMessageLevel & VMF_DML_ ## TYPE)) \
		break; \
	 char __MSG[1024] = { 0 }; \
	 snprintf(&__MSG[0], (sizeof __MSG), FMT, ## __VA_ARGS__); \
	 printf(# HEAD "/[%s] %s", TAG, &__MSG[0]); \
 } while (0)

#define LogE(TAG,  FMT, ...) LogMsg(E,  ERROR,      TAG, FMT, ## __VA_ARGS__)
#define LogW(TAG,  FMT, ...) LogMsg(W,  WARNING,    TAG, FMT, ## __VA_ARGS__)
#define LogI(TAG,  FMT, ...) LogMsg(I,  INFO,       TAG, FMT, ## __VA_ARGS__)
#define LogD(TAG,  FMT, ...) LogMsg(D,  DEBUG,      TAG, FMT, ## __VA_ARGS__)
#define LogT(TAG,  FMT, ...) LogMsg(T,  TRACE,      TAG, FMT, ## __VA_ARGS__)
#define LogP(TAG,  FMT, ...) LogMsg(P1, PROFILE,    TAG, FMT, ## __VA_ARGS__)
#define LogP2(TAG, FMT, ...) LogMsg(P2, PROFILE2,   TAG, FMT, ## __VA_ARGS__)
#define LogHW(TAG, FMT, ...) LogMsg(HW, PROFILE_HW, TAG, FMT, ## __VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif //__COMM_VMF_LOG_H__
