/*
 *
 * Copyright 2024 Kneron, Inc. All rights reserved.
 *
 *
 */

/* =========================================================================================== */
#ifndef __REFVOICESYNCCTRL_H__
#define __REFVOICESYNCCTRL_H__

/* ============================================================================================== */
#include <stdio.h>
#include <stdlib.h>

#include "RefVoiceSyncCtrl_Exports.h"

#define REFVOICESYNCCTRL_VERSION MAKEFOURCC(1, 4, 0, 0)

#define REFVOICESYNCCTRL_ID_VERSION "1.4.0.0"

#ifdef __cplusplus
extern "C" {
#endif

	SCODE RefVoiceSyncCtrl_Initial(HANDLE* phObject, TRefVoiceSyncCtrlInitOptions* ptInitOptions);
	SCODE RefVoiceSyncCtrl_Release(HANDLE* phObject);
	SCODE RefVoiceSyncCtrl_PutSignal(HANDLE hObject, SWORD* singal); // 
	SWORD* RefVoiceSyncCtrl_GetSignal(HANDLE hObject); // only one channel(if source is two channel, using left-channel)
	SCODE RefVoiceSyncCtrl_SetOptions(HANDLE hObject, TRefVoiceSyncCtrlOptions* ptOptions);
	SCODE RefVoiceSyncCtrl_GetVersionInfo(BYTE* pbyMajor, BYTE* pbyMinor, BYTE* pbyBuild, BYTE* pbyRevision);
	DWORD RefVoiceSyncCtrl_QueryMemSize(TRefVoiceSyncCtrlInitOptions* ptInitOptions);

#ifdef __cplusplus
}
#endif

/* ===============================================================================================*/
#endif	// __REFVOICESYNCCTRL_H__
