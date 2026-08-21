#ifndef PROC3A_H
#define PROC3A_H

#include <stdbool.h>
#include <stdarg.h>

#include "config_ae.h"
#include "config_awb.h"
#include "config_asc.h"
#include "video_source.h"
#include "asc_msg_format.h"

typedef VMF_VSRC_HANDLE_T *(*get_vsrc_func)(va_list);

int proc_3a_opt(MsgContext *ptMsgCtx, get_vsrc_func fnGetVsrc, ...);
void clean_3a_opt(void);

#endif
