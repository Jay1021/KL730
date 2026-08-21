/*
 *
 * Copyright 2024 Kneron, Inc. All rights reserved.
 *
 *
 */

/* =========================================================================================== */
#ifndef __REFVOICESYNCCTRL_EXPORT_H__
#define __REFVOICESYNCCTRL_EXPORT_H__

#include <sys/time.h>

/* ============================================================================================== */
#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3)  ((DWORD)(BYTE)(ch0) | ((DWORD)(BYTE)(ch1) << 8) | ((DWORD)(BYTE)(ch2) << 16) | ((DWORD)(BYTE)(ch3) << 24 ))
#endif //defined(MAKEFOURCC)

#ifndef BYTE
typedef unsigned char   BYTE;
#endif

#ifndef WORD
typedef unsigned short  WORD;
#endif

#ifndef SWORD
typedef short  SWORD;
#endif

#ifndef DWORD
typedef unsigned int	DWORD;
#endif

#ifndef HANDLE	// h
typedef void* HANDLE;
#endif

#if !defined(__wtypes_h__) && !defined(_SCODE_)
typedef unsigned int SCODE;
#define	_SCODE_
#endif

//
// general return codes
//
#ifndef S_OK
#define S_OK                           ((SCODE)  0)
#endif

// fail return codes
#ifndef S_FAIL
#define S_FAIL                         ((SCODE) -1)
#endif
#ifndef S_ZERO_TRIGGER_TIME
#define S_ZERO_TRIGGER_TIME            ((SCODE) -2)
#endif


typedef enum refVoiceSyncCtrl_option_flags
{
    PLAYBACK_TRIGGER_TIME = 1,
    CAPTURE_TRIGGER_TIME = 2,
    UNDERRUN_OCCUR = 3,
    OVERRUN_OCCUR = 4,
    TIME_SYSC = 5,
    UNDERRUN_TRIGGER_TIME = 6,
    OVERRUN_TRIGGER_TIME = 7
} ERefVoiceSyncCtrlOptionFlags;

/* ==============================================================================================*/
typedef struct refVoiceSyncCtrl_init_options
{
    DWORD dwVersion;

    DWORD dwChannel;

    DWORD dwSampleRate;

    DWORD dwFrameSize;

    DWORD dwRefTimeFineTune;

    DWORD dwState; // 1: Playback, 2: Capture

    DWORD dwPeriodNum;

} TRefVoiceSyncCtrlInitOptions;

typedef struct refVoiceSyncCtrl_options
{
    /*! Refer the User Guide.*/
    ERefVoiceSyncCtrlOptionFlags eOptionFlags;
    uintptr_t adwUserData[3];

} TRefVoiceSyncCtrlOptions;

#endif	// __REFVOICESYNCCTRL_EXPORT_H__
