/*
 *******************************************************************************
 *  Copyright (c) 2010-2025 VATICS(KNERON) Inc. All rights reserved.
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
#include <string.h>
#include <signal.h>
#include <pthread.h>

#include <audio_capture_mmap.h>
#include <audio_playback_mmap.h>

typedef struct
{
	//! playback file
	FILE *ptAudioFd;

	//! Audio playback config
	ATK_AUDIOPLAY_CONFIG_T tPlayCfg;
} playback_context;

static int g_bTerminate = 0;
FILE *g_ptAecOutputFd;

static void exit_process()
{
	g_bTerminate = 1;
}

static void sig_kill(int signo)
{
	fprintf(stderr, "[%s,%s] Receive SIGNAL %d!!!\n", __FILE__, __func__, signo);
	switch(signo)
	{
		case SIGTERM:
		case SIGINT:
			exit_process();
			break;
		default:
			break;
	}
}

static void print_usage(const char *ap_name)
{
	fprintf(stderr, "Usage:\n"
			"    %s -d audio_device_name -r sample_rate -f PCM_file [-h]\n"
			"Options:\n"
			"    -d                 PCM device name for ALSA (ex: hw:0,0).\n"
			"    -r                 Sample rate for audio.\n"
			"    -f                 Playback raw data(PCM) for test.\n"
			"    -D                 Turn on/off dumping input, output and playback raw data(PCM) files.\n"
			"    -h                 This help.\n", ap_name);

	fprintf(stderr, "ex:\n"
			"%s -d \"hw:0,0\" -r 16000 -f playback.pcm\n", ap_name);
}

static void audiocap_callback(const ATK_AUDIO_NOTIFY_DATA_INFO_T *audio_info, void* user_data)
{
	(void)user_data;
	if(audio_info->dwDataBytes > 0)
	{
		// printf("Get cap dwDataBytes %lu \n", audio_info->dwDataBytes);
		if (g_ptAecOutputFd) {
			fwrite(audio_info->ppbyAudioBufs[0], 1, audio_info->dwDataBytes, g_ptAecOutputFd);
		}
	}
	else
	{
		fprintf(stderr, "[%s, %s]: PCM error !!!\n", __FILE__, __func__);
	}
	return;
}

void* play_pcm_file(void *ptParam)
{
	playback_context *ptPlContext = (playback_context*)ptParam;
	ATK_AUDIOPLAY_HANDLE_T *ptPlyHd = NULL;
	// Audio output buffer.
	unsigned char *ptPlyBufs[ATK_AUDIO_MAX_CHANNELS] = {NULL};
	int nPeriodSize = -1, nReadSize = -1;

	if (NULL == ptPlContext->ptAudioFd) {
		fprintf(stderr, "[%s,%s] Can't open playback audio file.\n", __FILE__, __func__);
		return NULL;
	}

	// Initialize audio playback.
	ptPlyHd = ATK_AudioPlay_Init(&ptPlContext->tPlayCfg);
	if(NULL == ptPlyHd)
	{
		fprintf(stderr, "[%s,%s] Can't initialize the audio playback.\n", __FILE__, __func__);
		return NULL;
	}

	// Get the total bytes of data in one period.
	nPeriodSize = ATK_AudioPlay_GetPeriodFramesSize(ptPlyHd);
	// printf("nPeriodSize %d\n", nPeriodSize);

	// Get the first playber buffer.
	if(ATK_AudioPlay_PlayPeriodFrames(ptPlyHd, ptPlyBufs) < 0)
	{
		fprintf(stderr, "[%s,%s] Can't get the audio output buffer..\n", __FILE__, __func__);
		goto play_end;
	}

	while(!feof(ptPlContext->ptAudioFd) && !g_bTerminate) {
		nReadSize = fread(ptPlyBufs[0], 1, nPeriodSize, ptPlContext->ptAudioFd);
		if(ferror(ptPlContext->ptAudioFd))
		{
			fprintf(stderr, "[%s,%s] Read file failed.\n", __FILE__, __func__);
			fclose(ptPlContext->ptAudioFd);
           ptPlContext->ptAudioFd = NULL;
			goto play_end;
		}

		if (nReadSize != nPeriodSize) {
			fprintf(stderr, "Read play.pcm length is different from the period size. read size %d, period_frame_size = %d\n", nReadSize, nPeriodSize);
			fclose(ptPlContext->ptAudioFd);
           ptPlContext->ptAudioFd = NULL;
			goto play_end;
		}

		// Output the current buffer.
		if(ATK_AudioPlay_PlayPeriodFrames(ptPlyHd, ptPlyBufs) < 0)
		{
			fprintf(stderr, "[%s,%s] Can't get the audio output buffer..\n", __FILE__, __func__);
			goto play_end;
		}
	}
play_end:
	// Release audio playback.
	if (ptPlyHd) ATK_AudioPlay_Release(ptPlyHd);
	return NULL;
}

int main(int argc, char **argv)
{
	int opt = 0;
	pthread_t tPlPid = 0;
	char *pszAudioDev  = NULL;
	char *pszPlFileName = NULL;

	playback_context tPbCxt = {};
    ATK_AUDIOCAP_CONFIG_T tCapCfg = {};
	ATK_AUDIOCAP_HANDLE_T *ptCapHd = NULL;
	memset(&tPbCxt, 0, sizeof(playback_context));
	memset(&tCapCfg, 0, sizeof(ATK_AUDIOCAP_CONFIG_T));

	//! Audio settings
	tCapCfg.bIsInterleaved 		 = tPbCxt.tPlayCfg.bIsInterleaved = 1;
	tCapCfg.eFormat 			 = tPbCxt.tPlayCfg.eFormat = SND_PCM_FORMAT_S16_LE;
	tCapCfg.dwChannelsCount 	 = tPbCxt.tPlayCfg.dwChannelsCount = 2;
	tCapCfg.dwSampleRate 		 = tPbCxt.tPlayCfg.dwSampleRate = 16000;
	tCapCfg.dwPeriodsPerBuffer 	 = tPbCxt.tPlayCfg.dwPeriodsPerBuffer = 8;
	tCapCfg.dwPeriodSizeInFrames = tPbCxt.tPlayCfg.dwPeriodSizeInFrames = PERIOD_SIZE_IN_FRAMES;
	tCapCfg.bUseSimpleConfig 	 = tPbCxt.tPlayCfg.bUseSimpleConfig = 0;
	tCapCfg.pfnCallback = audiocap_callback;
	//! AEC Enable
	tCapCfg.bAecEnable = tPbCxt.tPlayCfg.bAecEnable = 1;
	//! Parameters for echo cancellation
	tCapCfg.tAecConfig.bEchoCancellation = 1;
	tCapCfg.tAecConfig.sdwFilterLength = 800;
	tCapCfg.tAecConfig.sdwEchoSuppression = -40;
	//! Parameters for noise suppression
	tCapCfg.tAecConfig.bNoiseSuppression = 1;
	tCapCfg.tAecConfig.sdwNoiseSuppressionLevel = -30;	//in dB
	tCapCfg.bDumpAecAudio = 0;

	while ((opt = getopt(argc, argv, "d:r:f:D:h")) != -1)
	{
		switch(opt)
		{
			case 'd':
				pszAudioDev = strdup(optarg);
				tCapCfg.szPcmName = tPbCxt.tPlayCfg.szPcmName = pszAudioDev;
				break;
			case 'r':
				tCapCfg.dwSampleRate = tPbCxt.tPlayCfg.dwSampleRate = atoi(optarg);
				break;
			case 'f':
				pszPlFileName = strdup(optarg);
				break;
			case 'D':
				tCapCfg.bDumpAecAudio = atoi(optarg);
				break;
			case 'h':
			default:
				print_usage(argv[0]);
				exit(EXIT_FAILURE);
		}
	}
	if ((NULL == pszAudioDev) || (NULL == pszPlFileName)) {
		print_usage(argv[0]);
		exit(EXIT_FAILURE);
	}
	printf("name %s %s, s-rate %u %u, file %s\n", tCapCfg.szPcmName, tPbCxt.tPlayCfg.szPcmName, 
			tCapCfg.dwSampleRate, tPbCxt.tPlayCfg.dwSampleRate, pszPlFileName);

	signal(SIGTERM, sig_kill);
	signal(SIGINT, sig_kill);

	//! AEC output PCM file
    g_ptAecOutputFd = fopen("aec_output.pcm", "wb");
    if (!g_ptAecOutputFd) {
        fprintf(stderr, "Open AEC output failed\n");
        goto main_end;
    }
	// Initialize the audio capture.
	ptCapHd = ATK_AudioCap_Init(&tCapCfg);
	if(ptCapHd == NULL)
	{
		fprintf(stderr, "[%s,%s] Can't initialize the audio capture.\n", __FILE__, __func__);
		goto main_end;
	}

    tPbCxt.ptAudioFd = fopen(pszPlFileName, "rb");
    if (NULL == tPbCxt.ptAudioFd) {
        fprintf(stderr, "Open record file failed\n");
        goto main_end;
    }
	pthread_create(&tPlPid, NULL, play_pcm_file, &tPbCxt);	
	pthread_join(tPlPid, NULL);

main_end:
	if (pszPlFileName) free(pszPlFileName);
	if (pszAudioDev) free(pszAudioDev);
	if (g_ptAecOutputFd) fclose(g_ptAecOutputFd);
	if (tPbCxt.ptAudioFd) fclose(tPbCxt.ptAudioFd);
   if (ptCapHd) ATK_AudioCap_Release(ptCapHd);
    return 0;
}
