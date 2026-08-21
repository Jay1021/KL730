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


#include <stdlib.h>
#include <stdio.h>
#include <sys/select.h>
#include <signal.h>
#include <sys/stat.h>
#include <errno.h>

#include <video_encoder.h>

#include <iniparser.h>
#include "RtspClnt_App.h"
#include <msg_broker.h>
#include "vmf_log.h"

#define RTSPC_CMD_FIFO_DIR     "/tmp/rtspc/"
int g_bTerminate = 0;


typedef enum command
{
	CONNECT,
	DISCONNECT,
	TERMINAL
}ECommand;

typedef struct app_info
{
    int         iClientNum;
    TRcApp      **aptRc;
    TRcAppConf  **aptRcConf;
} TApp;

typedef struct app_info_conf
{
    char    *szConfFile;
} TAppConf;

static int app_config(TApp *ptApp, char *szFile)
{
    dictionary* ptConf = NULL;
    char search_str[30] = {0};
    const char* str = NULL;
    char *szIspPath = NULL;
	char *szUsername = NULL;
	char *szPassword = NULL;
    unsigned int bReceiveOnly = 0;
    unsigned int bDump = 0;
    
    ptConf = iniparser_load(szFile);	
    if(ptConf == NULL)
    {
        printf("[%s:%s:%d] ""open conf file:%s fail""\n", __func__, __FILE__, __LINE__, szFile);
        exit(1);
    }

    
    snprintf(search_str, 30, "general:IspPath");
    str = iniparser_getstring(ptConf, search_str, NULL);
    if (str)
        szIspPath = strdup(str);
    printf("[%s] IspPath\t=%s\n", __func__, szIspPath);

    snprintf(search_str, 30, "general:Username");
    str = iniparser_getstring(ptConf, search_str, NULL);
    if (str)
        szUsername = strdup(str);
    printf("[%s] Username\t=%s\n", __func__, szUsername);
    
    snprintf(search_str, 30, "general:Password");
    str = iniparser_getstring(ptConf, search_str, NULL);
    if (str)
        szPassword = strdup(str);
    printf("[%s] Password\t=%s\n", __func__, szPassword);
    
    snprintf(search_str, 30, "general:ReceiveOnly");
    bReceiveOnly = iniparser_getint(ptConf, search_str, 0);
    printf("[%s] ReceiveOnly\t=%u\n", __func__, bReceiveOnly);
    
    snprintf(search_str, 30, "general:Dump");
    bDump = iniparser_getint(ptConf, search_str, 0);
    printf("[%s] Dump\t=%u\n", __func__, bDump);



	/*Fix clinet num to 1, only one VOC*/
    ptApp->iClientNum = 1;
    
    if(ptApp->iClientNum <= 0)
    {
        printf("[%s:%s:%d] ""client num must >= 1""\n", __func__, __FILE__, __LINE__);
        exit(1);
    }
    ptApp->aptRcConf = (TRcAppConf**)calloc(ptApp->iClientNum, sizeof(TRcAppConf*));
    for(int i=0;i<ptApp->iClientNum;++i)
    {
        TRcAppConf *ptRcConf;

        ptApp->aptRcConf[i] = (TRcAppConf*)calloc(1, sizeof(TRcAppConf));
        ptRcConf = ptApp->aptRcConf[i];

        ptRcConf->dwId = i+1;
        printf("[%s] client id=%d\n", __func__, i+1);

        snprintf(search_str, 30, "stream%u:TMode", i);
        ptRcConf->dwTMode = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] TMode\t=%u\n", __func__, ptRcConf->dwTMode);

        snprintf(search_str, 30, "stream%u:MMode", i);
        ptRcConf->dwMMode = iniparser_getint(ptConf, search_str, 3);
        printf("[%s] MMode\t=%u\n", __func__, ptRcConf->dwMMode);

        snprintf(search_str, 30, "stream%u:VocWidth", i);
        ptRcConf->dwVocWidth = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] VocWidth\t=%u\n", __func__, ptRcConf->dwVocWidth);
		
        snprintf(search_str, 30, "stream%u:VocStride", i);
        ptRcConf->dwVocStride = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] VocStride\t=%u\n", __func__, ptRcConf->dwVocStride);

        snprintf(search_str, 30, "stream%u:VocHeight", i);
        ptRcConf->dwVocHeight = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] VocHeight\t=%u\n", __func__, ptRcConf->dwVocHeight);

        snprintf(search_str, 30, "stream%u:EncWidth", i);
        ptRcConf->dwEncWidth = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] EncWidth\t=%u\n", __func__, ptRcConf->dwEncWidth);

        snprintf(search_str, 30, "stream%u:EncHeight", i);
        ptRcConf->dwEncHeight = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] EncHeight\t=%u\n", __func__, ptRcConf->dwEncHeight);

        snprintf(search_str, 30, "stream%u:EncFps", i);
        ptRcConf->dwEncFps = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] EncFps\t=%u\n", __func__, ptRcConf->dwEncFps);

        snprintf(search_str, 30, "stream%u:VocFrameMode", i);
        ptRcConf->eFrameMode = iniparser_getint(ptConf, search_str, 0);
        printf("[%s] VocFrameMode\t=%u\n", __func__, ptRcConf->eFrameMode);
		
        snprintf(search_str, 30, "stream%u:VocVocID", i);
        ptRcConf->eVocID = iniparser_getint(ptConf, search_str, 1);
        printf("[%s] VocVocID\t=%u\n", __func__, ptRcConf->eVocID);

        snprintf(search_str, 30, "stream%u:URL", i);        
        str = iniparser_getstring(ptConf, search_str, NULL);
        if (str)
            ptRcConf->szURL = strdup(str);        
        printf("[%s] URL\t=%s\n", __func__, ptRcConf->szURL);

        snprintf(search_str, 30, "stream%u:UserDefineVFile", i&0xF);
        str = iniparser_getstring(ptConf, search_str, NULL);
        if (str)
            ptRcConf->szUserDefineVFile = strdup(str);
        printf("[%s] UserDefineVFile\t=%s\n", __func__, ptRcConf->szUserDefineVFile);

        if(szIspPath) ptRcConf->szIspPath = strdup(szIspPath);
        if(szUsername) ptRcConf->szUsername = strdup(szUsername);
        if(szPassword) ptRcConf->szPassword = strdup(szPassword);
        ptRcConf->bReceiveOnly = bReceiveOnly;
        ptRcConf->bDump = bDump;
        
        if(ptRcConf->bDump == TRUE)
        {
            snprintf(search_str, 30, "video%u:stream", i);
            ptRcConf->szVFile = strdup(search_str);
            printf("[%s:%s:%d] ""V file\t=%s""\n", __func__, __FILE__, __LINE__, ptRcConf->szVFile);

            snprintf(search_str, 30, "audio%u:stream", i);
            ptRcConf->szAFile = strdup(search_str);
            printf("[%s:%s:%d] ""A file\t=%s""\n", __func__, __FILE__, __LINE__, ptRcConf->szAFile);
        }
    }
    
    if (szIspPath)
        free(szIspPath);
    if (szUsername)
        free(szUsername);
    if (szPassword)
        free(szPassword);
    iniparser_freedict(ptConf);
    
    return S_OK;
}
TApp *app_new(TAppConf *ptConf)
{
    TApp    *ptApp;
    int     i;

    if(!ptConf) return NULL;

    ptApp = (TApp*)calloc(1, sizeof(TApp));
    if(ptApp == NULL) return ptApp;

    app_config(ptApp, ptConf->szConfFile);

    ptApp->aptRc = (TRcApp**)calloc(ptApp->iClientNum, sizeof(TRcApp*));
    for(i=0;i<ptApp->iClientNum;++i)
    {
        ptApp->aptRc[i] = (TRcApp*)rcapp_new(ptApp->aptRcConf[i]);
        if(ptApp->aptRc[i] == NULL)
        {
            printf("[%s:%s:%d] ""new rcapp fail""\n", __func__, __FILE__, __LINE__);
            exit(1);
        }
    }

    return ptApp;
}
void app_delete(TApp *ptApp)
{
    int i;

    if(!ptApp)
		return;

    for(i=0;i<ptApp->iClientNum;++i) {
        rcapp_delete(ptApp->aptRc[i]);

        if (ptApp->aptRcConf[i]->szURL)
			free(ptApp->aptRcConf[i]->szURL);
        if(ptApp->aptRcConf[i]->szIspPath)
            free(ptApp->aptRcConf[i]->szIspPath);
        if (ptApp->aptRcConf[i]->szUsername)
			free(ptApp->aptRcConf[i]->szUsername);
        if (ptApp->aptRcConf[i]->szPassword)
			free(ptApp->aptRcConf[i]->szPassword);
        if (ptApp->aptRcConf[i]->szVFile)
			free(ptApp->aptRcConf[i]->szVFile);
        if (ptApp->aptRcConf[i]->szAFile)
			free(ptApp->aptRcConf[i]->szAFile);
        if (ptApp->aptRcConf[i]->szUserDefineVFile)
			free(ptApp->aptRcConf[i]->szUserDefineVFile);
        if (ptApp->aptRcConf[i])
			free(ptApp->aptRcConf[i]);
    }
    if (ptApp->aptRcConf)
		free(ptApp->aptRcConf);
    if (ptApp->aptRc)
		free(ptApp->aptRc);
    free(ptApp);
}

int app_connect(TApp *ptApp)
{
    int i;
    for(i=0;i<ptApp->iClientNum;++i)
    {
        rcapp_connect(ptApp->aptRc[i]);
    }
    return 1;
}
int app_disconnect(TApp *ptApp)
{
    int i;
    for(i=0;i<ptApp->iClientNum;++i)
    {
        rcapp_disconnect(ptApp->aptRc[i]);
    }
    return 1;
}

static void msg_callback(MsgContext* msg_context, void* user_data)
{
	TApp	*ptApp = (TApp*) user_data;
	printf("msg_context->pszHost=%s, msg_context->pszCmd=%s msg_context->pbyData=%d\n", 
			msg_context->pszHost, msg_context->pszCmd, *msg_context->pbyData);

	if (!strcasecmp(msg_context->pszHost, "rtspc")) {
		if (!strcasecmp(msg_context->pszCmd, "command")) {
			switch (*msg_context->pbyData) {
				case CONNECT:
					app_connect(ptApp);
					break;
				case DISCONNECT:
					app_disconnect(ptApp);
					break;
				case TERMINAL:
   					g_bTerminate = 1;
					break;
			}
		}
	}
/*
     else if (!strcasecmp(msg_context->pszHost, "encoder0")) {
		if (!strcasecmp(msg_context->pszCmd, "start")) {
			//app_connect(ptApp);
		} else if (!strcasecmp(msg_context->pszCmd, "stop")) {
			//app_disconnect(ptApp);
		} else if (!strcasecmp(msg_context->pszCmd, "forceCI")) {
			memcpy(ptApp->aptRc[0]->tVideoWriterSrbBuf.buffer, ptApp->aptRc[0]->abyVConf, VMF_VENC_OUTPUT_SRB_CONF);
			SRB_SendGetWriterBuff(ptApp->aptRc[0]->ptVideoWriter, &ptApp->aptRc[0]->tVideoWriterSrbBuf);
		} else if (!strcasecmp(msg_context->pszCmd, "forceIntra")) {
			//VMF_VENC_SetIntra(g_ptVencHandle);
		}
	}
*/
	if (msg_context->bHasResponse) {
		msg_context->dwDataSize = 0;
	}
}

void Sig_Handler(int iSigNo)
{
    if(iSigNo == SIGINT)
    {
        //printf("[%s:%s:%d] ""Get SIGINT""\n", __func__, __FILE__, __LINE__);
        printf("[%s] Get SIGINT\n", __func__);
    }
    g_bTerminate = 1;
}

int main(int argc, char *argv[])
{

    TAppConf    tAppConf;
	TApp		*ptApp;
	int ret;

    if(argc != 2)
    {
        printf("usage:%s conf_file\n", argv[0]);
        exit(1);
    }

    ret = mkdir(RTSPC_CMD_FIFO_DIR, S_IRWXU);
    if(ret) {
        printf("[%s:%d]mkdir (%d) %s\n", __func__, __LINE__, errno, strerror(errno));
    }else{
        ret = mkfifo(RTSPC_CMD_FIFO_DIR"command.fifo", S_IRWXU);
        if(ret) printf("[%s:%d] mkfifo fail\n", __func__, __LINE__);
    }
    //VMF_SetDebugMessageLevel(VMF_DML_DEBUG);
    signal(SIGINT,  &Sig_Handler);//EXIT
    signal(SIGTERM, &Sig_Handler);

    tAppConf.szConfFile = argv[1];
    ptApp = app_new(&tAppConf);

    app_connect(ptApp);

    MsgBroker_Run(RTSPC_CMD_FIFO_DIR"command.fifo", msg_callback, ptApp, &g_bTerminate);

    app_disconnect(ptApp);
	app_delete(ptApp);

    return 0;
}

