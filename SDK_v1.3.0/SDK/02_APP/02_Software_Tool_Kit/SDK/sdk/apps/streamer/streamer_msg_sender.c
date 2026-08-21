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
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <float.h>

#include <streamer_msg_format.h>
#include <msg_broker.h>
#include <msg_video.h>
#include <getopt.h>
#include "focus_osd.h"
#include <config_isp.h>
#include <config_vsrc.h>

#include <video_encoder.h>

/**
 * @enum      ECmdType
 * @brief       The command type supported by mstrm_msg_sender, i.e., with the short option "-C".
 */
typedef enum msg_cmd_type
{
	CMD_FEC = 0,	/*!< Command for setting up fisheye correction */
	CMD_ENC,		/*!< Command for setting up encoder */
	CMD_SRC,		/*!< Command for setting up system */
	CMD_EIS,		/*!< Command for setting up EIS */
	CMD_MAX		/*!< The maximum number of command types */
} ECmdType;

static void print_usage(const char *name)
{
	printf("Usage:\n"
		"    %s -C cmd type \n"
		"\t-C %d(FEC): stream number(s), app type(a), mode(m), \n"
		"\t\t lens type(l), focal(f), eptz(e),curvature(u), slope(o), dst offset x(x), \n"
		"\t\t dst offset y(y), dst xy ratio(r), pan(p), tilt(t), zoom(z), dewarp size(W)\n"
		"\t-C %d(Encode): stream number(s), codec(d), fps(F), gop(G), \n"
		"\t\t bitrate(B), rate ctrl(R), start(S), resolution(W), PIQ(Q)\n"
		"\t\t qp(q), crop_video(V), ROI(roi)\n"
		"\t-C %d(Source): stream number(s), OSD(O),\n"
		"\t\t set snapshot QP(snapshotQP), set snapshot path(snapshotPath), get a snapshot(snapshot_rs),\n"
		"\t\t FEC calibration(cal), resume control(resume), resume debug(resume_d), IFPE capability(cap) \n"
		"\t[-e cell_index step_number pan_unit tilt_unit zoom_unit]\n"
		"\t[-R min_IQP max_IQP min_PQP max_PQP (setting on CBR mode)]\n"
		"\t[-W width height]\n"
		"\t[-p pan] [-t tilt] [-z zoom] \n"
		"\t[-V crop_video_x crop_video_y crop_request_W crop_request_H]\n"
		"\t[--roi enable win_idx start_x start_y end_x end_y qp]\n"
		"\t[--snapshotQP snapshot_qp] [--snapshotPath snapshot_path] \n"
		"\t[--snapshot_rs rs_width rs_height]\n"
		"\t[--ifpmask enable mask_start_x mask_start_y mask_request_W mask_request_H]\n"
		"\t[--ispmask enable x0 y0 x1 y1 x2 y2 ..... x[polygon_edge-1] y[polygon_edge-1]]\n"
		"\t[--cal write_file apply] \n"
		"\t[--dualmode mode] \n"
		"\t[--dualzoom zoom_value] \n"
		"\t[--enablefocusOSD enable] \n"
		"\t[--setfocusOSD index enable] \n"
		"\t[--showfps action (0:disable, 1:enable)] \n"
		"\t[--ispee bEnable bCplxAdptEn bDistAdptEn bDistAdptEn bOvershootClampEn\n"
		"\t\t dwOvershootMax dwOvershootMin bLumaAdptEn dwHPFShiftBit dwHPFCoring dwHPFGain\n"
		"\t\t dwEEPostGain dwCplxGain dwCplxShiftBit dwCplxCoring dwDAHorzThdL dwDAVertThdL\n"
		"\t\t aiCplxCoeff[9] aiHPFCoeff[9] adwLACurveX[9] adwLACurveY[9] dwDAHorzThdH dwDAVertThdH]\n"
		"\t[--resume ae_stable_control skipped_frames]\n"
		"\t[--aesmode action (0:free-run, 1:sequential)] \n"
		"\t[--spin spin_value \n"
		"\t-C %d(EIS): --eis_pr predict_ratio,\n"
		"\t[--show_eis action (0:disable, 1:enable] \n"
		"\t[-h] \n", name, CMD_FEC, CMD_ENC, CMD_SRC, CMD_EIS);
}

void send_msg(MsgContext *msg, uint8_t *data, size_t data_size)
{
	msg->dwHostLen  = strlen(msg->pszHost) + 1;
	msg->dwCmdLen   = strlen(msg->pszCmd) + 1;
	msg->dwDataSize = data_size;
	msg->pbyData      = data;
	msg->bHasResponse = 1;
	printf("[send_msg]\n");
	MsgBroker_SendMsg(VENC_CMD_FIFO, msg);
}

int main(int argc, char** argv)
{
	int opt;
	size_t NameLength = 20;
	char host_name[NameLength];
	MsgContext msg_context;
	extern int optind, optopt;

	int cmd_type = UNSET_INT; 		// 0: FEC, 1: Encoder, 2: Source, 3: Auto scene
	int s_stream = UNSET_INT;		// stream number

	// FEC parameter
	int m_mode = UNSET_INT;			// layout mode
	int a_app_type = UNSET_INT;		// app type
	int l_lens = UNSET_INT;			// lens type
	float f_focal = FLT_MAX;	    // focal length
	float u_curvature = FLT_MAX;    // curvature
	float o_slope = FLT_MAX;	    // slope
	float x_dstX = FLT_MAX;		    // dst offset x
	float y_dstY = FLT_MAX;		    // dst offset y
	float r_dstRatio = FLT_MAX;	    // dst xy ratio
	float p_pan = FLT_MAX;		    // pan
	float t_tilt = FLT_MAX;		    // tilt
	float z_zoom = FLT_MAX;		    // zoom
	int e_index = 0;		        // eptz: cell index
	int e_step = 1;					// eptz: step
	float e_p_unit = FLT_MAX;		// eptz: pan unit
	float e_t_unit = FLT_MAX;		// eptz: tilt unit
	float e_z_unit = FLT_MAX;		// eptz: zoom unit
	int dual_m_mode = UNSET_INT;	// dual fec mode only 1 and 0 0: ORI 1: V360 
	float dual_zoom = FLT_MAX;	    // dual zoom
	char* pt_dat_path = NULL;		// dat file path
	float spin_spin = FLT_MAX;		// spin

	// Encoder parameter	
	int d_codec = UNSET_INT;		// codec type - 0: H.264, 1: H.265, 2: MJPG
	int F_fps = UNSET_INT;			// fps
	int G_gop = UNSET_INT;			// gop
	int B_bitrate = UNSET_INT;		// bitrate
	int q_qp = UNSET_INT;			// QP
	int R_minIQP = UNSET_INT;		// min I QP
	int R_maxIQP = UNSET_INT;		// max I QP
	int R_minPQP = UNSET_INT;		// min P QP
	int R_maxPQP = UNSET_INT;		// max P QP
	int S_start = UNSET_INT;		// enable
	int W_resWidth = UNSET_INT;		// resolution width
	int W_resHeight = UNSET_INT;	// resolution height

	int V_cropStartX = UNSET_INT;	// Crop start X
	int V_cropStartY = UNSET_INT;	// Crop start Y
	int V_cropRequestW = UNSET_INT;	// Crop W
	int V_cropRequestH = UNSET_INT;	// Crop H
	int showfps = UNSET_INT;		// show fps without media player  

	// Source parameter
	int snapshotQP = UNSET_INT;	    // snapshot QP
	char* snapshotPath = NULL;	    // snapshot path
	int snapshot_rs_info[2] = {UNSET_INT, UNSET_INT};   // snapshot resize info
	int O_osd_stream = UNSET_INT;	// stream number of OSD
	char* O_osd = NULL;				// OSD string
	int roi_enable = UNSET_INT;	
	int roi_win_idx = UNSET_INT;	
	int roi_start_x = UNSET_INT;	
	int roi_start_y = UNSET_INT;	
	int roi_end_x = UNSET_INT;	
	int roi_end_y = UNSET_INT;
	int roi_qp = UNSET_INT;	
	//int v_VaticsDataEn = UNSET_INT;
	int cache_w = UNSET_INT;
	int cache_h = UNSET_INT;
	int MaskIFPEnable = UNSET_INT;  // IFP Mask enable
	int MaskISPEnable = UNSET_INT;  // ISP Mask enable
	int PolygonEdge = UNSET_INT;    // Mask edge
	int MaskStartX = UNSET_INT;	    // Mask start X
	int MaskStartY = UNSET_INT;	    // Mask start Y
	int MaskRequestW = UNSET_INT;	// Mask W
	int MaskRequestH = UNSET_INT;	// Mask H

	int hdr_action = UNSET_INT;
	int cal_write_file = UNSET_INT;
	int cal_apply = UNSET_INT;
	int enable_focus_osd = UNSET_INT;       // set Enable/Disable Focus osd function
	int focus_index = UNSET_INT;	// set foucs index
	int focus_enable = UNSET_INT;	// set foucs enable/disable
	VMF_ISP_EE_CONFIG_T tIspEe;
	tIspEe.bEnable = UNSET_INT;	
	int resume_ae_stable = UNSET_INT;
	int resume_skip_frame = UNSET_INT;
	int resume_debug_yuv = UNSET_INT;
	int E_eisEnable = UNSET_INT;
	int enableblack = UNSET_INT;
	int eis_boundary = UNSET_INT;
	float eis_pr = FLT_MAX;
	int sdwShowEisInfo = UNSET_INT;

	VMF_POINT_T points[VMF_MAX_ISP_PM_POINT_SIZE];
	memset(points, 0, sizeof(VMF_POINT_T)*VMF_MAX_ISP_PM_POINT_SIZE);

	// Auto scene parameter
		enum { kSnapshotQP = 1025, kSnapshotPath, kSnapshot_rs, kROI, kCache, kIfpmask, kIspmask, kHdr, kCal, kDualmode, 
			kDualzoom, kEnableFocusOSD, kSetFocusOSD, kShowfps, kIspee, kResume, 
			kResumeDebug, kSetBlack, kSpin, kEisBoundary, kShowEisInfo, kEisPredictRatio};

		static struct option long_options[] = {
			{"snapshotQP",            required_argument,      0,      kSnapshotQP},
			{"snapshotPath",       	  required_argument,      0,      kSnapshotPath},
			{"snapshot_rs",       	  required_argument,      0,      kSnapshot_rs},
			{"roi",     		   	  required_argument,      0,      kROI},
			{"cache",     		      required_argument,      0,      kCache},
			{"ifpmask",               required_argument,      0,      kIfpmask},
			{"ispmask",               required_argument,      0,      kIspmask},
			{"hdr",          		  required_argument,      0,      kHdr},
			{"cal",          		  required_argument,      0,      kCal},
			{"dualmode",          	  required_argument,      0,      kDualmode},
			{"dualzoom",          	  required_argument,      0,      kDualzoom},
			{"enablefocusOSD",        required_argument,      0,      kEnableFocusOSD},
			{"setfocusOSD",           required_argument,      0,      kSetFocusOSD},
			{"showfps",          	  required_argument,      0,      kShowfps},
			{"ispee",          	      required_argument,      0,      kIspee},
			{"resume",          	  required_argument,      0,      kResume},
			{"resume_d",          	  required_argument,      0,      kResumeDebug},
			{"set_black",          	  required_argument,      0,      kSetBlack},
			{"spin",          	  	  required_argument,      0,      kSpin},
			{"eisboundary",    	  	  required_argument,      0,      kEisBoundary},
			{"eis_pr",      	  	  required_argument,      0,      kEisPredictRatio},
			{"show_eis",    	  	  required_argument,      0,      kShowEisInfo},
			{0,             					     0,       0,      0}
		};		

	while (1)
	{
		int option_index = 0;
			
		opt = getopt_long(argc, argv, "C:s:a:m:l:f:u:o:x:y:r:p:t:z:e:q:d:F:G:B:R:S:W:v:D:P:V:A:O:I:H:E:h", long_options, &option_index);

		if (-1 == opt)
			break;

		switch(opt)
		{
			case 'C':	cmd_type = atoi(optarg); break;
			case 's':	s_stream = atoi(optarg); break;
			// FEC parameter
			case 'a':	a_app_type = atoi(optarg); break;
			case 'm':	m_mode = atoi(optarg); break;
			case 'l':	l_lens = atoi(optarg); break;
			case 'f':	f_focal = atof(optarg); break;
			case 'u':	u_curvature = atof(optarg); break;
			case 'o':	o_slope = atof(optarg); break;
			case 'x':	x_dstX = atof(optarg); break;
			case 'y':	y_dstY = atof(optarg); break;
			case 'r':	r_dstRatio = atof(optarg); break;
			case 'p':	p_pan = atof(optarg); break;
			case 't':	t_tilt = atof(optarg); break;
			case 'z':	z_zoom = atof(optarg); break;
			case 'e':
			{
				e_index = atoi(optarg); 
				if (optind < argc) e_step   = atof(argv[optind++]);
				if (optind < argc) e_p_unit = atof(argv[optind++]);
				if (optind < argc) e_t_unit = atof(argv[optind++]);
				if (optind < argc) e_z_unit = atof(argv[optind++]);
				else {
					printf("Err: -e cell_idx step_number pan_unit tilt_unit zoom_unit\n");
					exit(1);
				}
				break;
			}	
			case 'H': pt_dat_path = strdup(optarg); break;
			// Encoder parameter
			case 'd':	d_codec = atoi(optarg); break;
			case 'F':	F_fps = atoi(optarg); break;
			case 'G':	G_gop = atoi(optarg); break;
			case 'B':	B_bitrate = atoi(optarg); break;
			case 'q':	q_qp = atoi(optarg); break;
			case 'R':	
			{
                R_minIQP = atoi(optarg); 
				if (optind < argc) R_maxIQP = atoi(argv[optind++]);
                if (optind < argc) R_minPQP = atoi(argv[optind++]);
				if (optind < argc) R_maxPQP = atoi(argv[optind++]);
				else {
					printf("Err: -R minIQP maxIQP minPQP maxPQP\n");
					exit(1);
				}
				break;
			}							
			case 'S':	S_start = atoi(optarg); break;
			case 'W':	
			{
				W_resWidth = atoi(optarg); 
				if (optind < argc) W_resHeight = atoi(argv[optind++]);
				else {
					printf("Err: -W width height\n");
					exit(1);
				}
				break;
			}
			case 'E':	E_eisEnable = atoi(optarg); break;
			case 'V':
			{
				V_cropStartX = atoi(optarg);
				if (optind < argc) V_cropStartY = atoi(argv[optind++]);
				if (optind < argc) V_cropRequestW = atoi(argv[optind++]);
				if (optind < argc) V_cropRequestH = atoi(argv[optind++]);
				else {
					printf("Err: -V crop_video_x crop_video_y crop_request_W crop_request_H\n");
					exit(1);
				}
				if (V_cropRequestW < 128 || V_cropRequestW > 8192 || V_cropRequestH < 128 || V_cropRequestH > 8192 )
				{
					printf("Err: crop_request_W and crop_request_H must be larger than 128 and smaller than 8192.\n");
					exit(1);
				}				
				break;	
			}
			case 'O':	
			{
				O_osd_stream = atoi(optarg);
				if (optind < argc)
					O_osd = strdup(argv[optind++]); 
				else {
					printf("Err: -O stream_num osd_str\n");
					exit(1);
				}
				break;
			}
			case kSnapshotQP:	snapshotQP = atoi(optarg); break;
			case kSnapshotPath:	snapshotPath = strdup(optarg); break;
			case kSnapshot_rs:
			{
				if (optind < argc) snapshot_rs_info[0] = atoi(optarg);
				if (optind < argc) snapshot_rs_info[1] = atoi(argv[optind++]);
				else {
					printf("Err: --snapshot_rs rs_width rs_height\n");
					exit(1);
				}
				break;
			}
			case kROI: {
				roi_enable = atoi(optarg);
				if (optind < argc) roi_win_idx = atoi(argv[optind++]);
				if (optind < argc) roi_start_x = atoi(argv[optind++]);
				if (optind < argc) roi_start_y = atoi(argv[optind++]);
				if (optind < argc) roi_end_x = atoi(argv[optind++]);
				if (optind < argc) roi_end_y = atoi(argv[optind++]);
				if (optind < argc) roi_qp = atoi(argv[optind++]);
				else {
					printf("Err: --roi enable win_idx start_x start_y end_x end_y qp\n");
					exit(1);
				}				
				break;
			}
			case kCache: {
				cache_w = atoi(optarg);
				if (optind < argc) cache_h = atoi(argv[optind++]);
				else {
					printf("Err: --cache width height\n");
					exit(1);
				}				
				break;
			}
			case kIfpmask:
			{
				MaskIFPEnable = atoi(optarg);
				if (optind < argc) MaskStartX = atoi(argv[optind++]);
				if (optind < argc) MaskStartY = atoi(argv[optind++]);
				if (optind < argc) MaskRequestW = atoi(argv[optind++]);
				if (optind < argc) MaskRequestH = atoi(argv[optind++]);
				else {
					printf("Err: --ifpmask enable mask_start_x mask_start_y mask_request_W mask_request_H\n");
					exit(1);
				}				
				break;
			}
			case kIspmask:
			{
				MaskISPEnable = atoi(optarg);
				for(PolygonEdge=0;PolygonEdge<VMF_MAX_ISP_PM_POINT_SIZE;PolygonEdge++) {
					if (optind < argc)
						points[PolygonEdge].dwX= atoi(argv[optind++]);
					else {
						break;
					}
					if (optind < argc)
						points[PolygonEdge].dwY= atoi(argv[optind++]);
					else {
						printf("The number of edge points is not paired, select the edge as %d\n", PolygonEdge);
						break;
					}
				}
				if (optind < argc){
					printf("Err: The number of edges must be less than %d \n", VMF_MAX_ISP_PM_POINT_SIZE);
					exit(1);
				}
				if(PolygonEdge < 3){
					printf("Err: The number of edges must be large than 2\n");
					exit(1);
				}
				printf("Isp mask edge is %d\n", PolygonEdge);
				break;
			}
			case kHdr: {
				hdr_action = atoi(optarg);
				break;
			}
			case kCal: {
				cal_write_file = atoi(optarg);
				if (optind < argc) cal_apply = atoi(argv[optind++]);
				else {
					printf("Err: --cal write_file apply\n");
					exit(1);
				}
				break;
			}		
			case kDualmode: {
				dual_m_mode = atoi(optarg);
				break;
			}
			case kDualzoom: {
				dual_zoom = atof(optarg);
				break;
			}

			case kSetFocusOSD:
			{
				focus_index = atoi(optarg);
				if (optind < argc) focus_enable = atoi(argv[optind++]);
				else {
					printf("Err: --setfocusOSD index enable\n");
					exit(1);
				}
				break;	
			}
			case kEnableFocusOSD:
			{
				enable_focus_osd = atoi(optarg);
				break;	
			}			
			case kShowfps: {
				showfps = atoi(optarg);
				break;
			}
			case kIspee: {
				memset(&tIspEe, 0, sizeof(VMF_ISP_EE_CONFIG_T));
				tIspEe.bEnable = atoi(optarg);
				if (optind < argc) tIspEe.bCplxAdptEn = atoi(argv[optind++]);
				if (optind < argc) tIspEe.bDistAdptEn = atoi(argv[optind++]);
				if (optind < argc) tIspEe.bOvershootClampEn = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwOvershootMax = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwOvershootMin = atoi(argv[optind++]);
				if (optind < argc) tIspEe.bLumaAdptEn = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwHPFShiftBit = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwHPFCoring = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwHPFGain = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwEEPostGain = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwCplxGain = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwCplxShiftBit = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwCplxCoring = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwDAHorzThdL = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwDAVertThdL = atoi(argv[optind++]);
				for(int i = 0; i < 9; ++i) {
					if (optind < argc) tIspEe.aiCplxCoeff[i] = atoi(argv[optind++]);
				}
				for(int i = 0; i < 9; ++i) {
					if (optind < argc) tIspEe.aiHPFCoeff[i] = atoi(argv[optind++]);
				}
				for(int i = 0; i < 9; ++i) {
					if (optind < argc) tIspEe.adwLACurveX[i] = atoi(argv[optind++]);
				}
				for(int i = 0; i < 9; ++i) {
					if (optind < argc) tIspEe.adwLACurveY[i] = atoi(argv[optind++]);
				}
				if (optind < argc) tIspEe.dwDAHorzThdH = atoi(argv[optind++]);
				if (optind < argc) tIspEe.dwDAVertThdH = atoi(argv[optind++]);
				else {
					printf("Err: --ispee bEnable bCplxAdptEn bDistAdptEn bDistAdptEn bOvershootClampEn\n"
						"\t dwOvershootMax dwOvershootMin bLumaAdptEn dwHPFShiftBit dwHPFCoring dwHPFGain\n"
						"\t dwEEPostGain dwCplxGain dwCplxShiftBit dwCplxCoring dwDAHorzThdL dwDAVertThdL\n"
						"\t aiCplxCoeff[9] aiHPFCoeff[9] adwLACurveX[9] adwLACurveY[9] dwDAHorzThdH dwDAVertThdH\n");
					exit(1);
				}
				break;
			}
			case kResume: {
				resume_ae_stable = atoi(optarg);
				if (optind < argc) resume_skip_frame = atoi(argv[optind++]);
				break;
			}
			case kResumeDebug: {
				resume_debug_yuv = atoi(optarg);
				break;
			}
			case kSetBlack: {
				enableblack = atoi(optarg);
				break;
			}
			case kSpin: {
				spin_spin = atof(optarg);
				break;
			}
			case kEisBoundary: {				
				eis_boundary = atoi(optarg);				
				break;			
			}
			case kEisPredictRatio: {
				eis_pr = atof(optarg);
				break;
			}
			case kShowEisInfo: {
				sdwShowEisInfo = atoi(optarg);
				break;
			}
			default:
			case 'h':
					print_usage(argv[0]);	
					exit(1);
		}
	}
	
	memset(&msg_context, 0, sizeof(MsgContext));
	memset(host_name, 0, NameLength);
	switch (cmd_type) {
		case CMD_FEC:	/* setupFC */
		{
			snprintf(host_name, NameLength, "fec");
			msg_context.pszHost = host_name;

			if ((UNSET_INT != W_resWidth) && (UNSET_INT != W_resHeight)) {
				msg_context.pszCmd = MSG_FEC_DEWARP_SIZE;
				msg_dewarp_t dewarp_msg;
				dewarp_msg.width = W_resWidth;
				dewarp_msg.height = W_resHeight;
				if(pt_dat_path)
					snprintf( dewarp_msg.dat_path, PATH_SIZE, "%s", pt_dat_path);
				send_msg(&msg_context, (uint8_t*)&dewarp_msg, sizeof(msg_dewarp_t));
				if(pt_dat_path)
					free(pt_dat_path);
			}
			else if ((UNSET_INT != cache_w) && (UNSET_INT != cache_h)) {
				msg_context.pszCmd = MSG_FEC_BLK_SIZE;
				msg_dewarp_t dewarp_msg;
				dewarp_msg.width = cache_w;
				dewarp_msg.height = cache_h;
				send_msg(&msg_context, (uint8_t*)&dewarp_msg, sizeof(msg_dewarp_t));
			}			
			else if (UNSET_INT != dual_m_mode) {
				msg_context.pszCmd = MSG_DUAL_FEC_SETUP;
				send_msg(&msg_context, (uint8_t*)&dual_m_mode, sizeof(int));
			}
			else if (FLT_MAX != dual_zoom) {
				msg_context.pszCmd = MSG_DUAL_FEC_ZOOM;
				send_msg(&msg_context, (uint8_t*)&dual_zoom, sizeof(int));
			}
			else {
				if (UNSET_INT == s_stream ) {
					printf("[streamer_msg_sender] Didn't set stream number.\n");
					break;
				}
				msg_fec_t fec_msg;
				memset(&fec_msg, 0, sizeof(msg_fec_t));
				
				msg_context.pszCmd = MSG_FEC_SETUP;
				
				/*  send msg_fec_t structure */
				fec_msg.output_index = s_stream;  
				fec_msg.mode = m_mode;				
				fec_msg.app_type = a_app_type;
				fec_msg.lens = l_lens;

				fec_msg.pan = p_pan;
				fec_msg.tilt = t_tilt;
				fec_msg.zoom = z_zoom;
				fec_msg.focal = f_focal;
				
				fec_msg.cell_idx = e_index;
				fec_msg.step = e_step;
				fec_msg.pan_step  = e_p_unit;
				fec_msg.tilt_step = e_t_unit;
				fec_msg.zoom_step = e_z_unit;

				fec_msg.curvature = u_curvature;
				fec_msg.slope = o_slope;
				fec_msg.dst_offset_x = x_dstX;
				fec_msg.dst_offset_y = y_dstY;		
				fec_msg.dst_xy_ratio = r_dstRatio;					
				fec_msg.spin = spin_spin;
				
				printf("[fec] stream=%d, mode=%d, focal=%.2f, cell_idx=%d step=%d ptz_unit=(%2.2f, %2.2f, %2.2f),"
					" app_type=%d, lens_type=%d, dst_xy=(x:%2.2f, y:%2.2f, xr_ratio:%2.2f), spin:%2.2f \n",
				fec_msg.output_index, fec_msg.mode, fec_msg.focal, fec_msg.cell_idx, fec_msg.step, fec_msg.pan_step, 
				fec_msg.tilt_step, fec_msg.zoom_step, fec_msg.app_type, fec_msg.lens, fec_msg.dst_offset_x, 
				fec_msg.dst_offset_y, fec_msg.dst_xy_ratio, spin_spin);
		
				send_msg(&msg_context, (uint8_t*)&fec_msg, sizeof(msg_fec_t));
			}
			break;
		}
		case CMD_ENC:
		{
			if (UNSET_INT == s_stream ) {
				printf("[streamer_msg_sender] Didn't set stream number.\n");
				break;
			}
			snprintf( host_name, NameLength, "encoder%d", s_stream );
			msg_context.pszHost = host_name;

			if ((UNSET_INT != d_codec) || (UNSET_INT != F_fps) || (UNSET_INT != G_gop) || (UNSET_INT != B_bitrate) ||
				(UNSET_INT != q_qp)  || 
				(UNSET_INT != W_resWidth) || (UNSET_INT != W_resHeight) ||
				(UNSET_INT != R_minIQP) || (UNSET_INT != R_maxIQP) || (UNSET_INT != R_minPQP) || (UNSET_INT != R_maxPQP))
			{
				// changeVideo
				msg_context.pszCmd = MSG_VENC_CHANGE_VIDEO;			
				//printf("ch=%d, type=%d, w=%d, h=%d, fps=%d, qp=%d, gop=%d, bitrate=%d\n", ch, type, w, h, fps, qp, gop, bitrate);			

				msg_video_t video_msg;

				video_msg.type = d_codec;
				video_msg.w = W_resWidth;
				video_msg.h = W_resHeight;
				video_msg.fps = F_fps;
				video_msg.qp = q_qp;		
				video_msg.gop = G_gop;
				video_msg.bitrate = B_bitrate;
				video_msg.minIQp = R_minIQP;
				video_msg.maxIQp = R_maxIQP;
                video_msg.minPQp = R_minPQP;
				video_msg.maxPQp = R_maxPQP;

				send_msg(&msg_context, (uint8_t*)&video_msg, sizeof(msg_video_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);		
			}				
			if( UNSET_INT != S_start )
			{
				msg_context.pszCmd = MSG_VENC_START;
				send_msg(&msg_context, NULL, 0);	
			}
			if ((UNSET_INT != V_cropStartX) && (UNSET_INT != V_cropStartY) && 
				(UNSET_INT != V_cropRequestW) && (UNSET_INT != V_cropRequestH))
			{
				msg_context.pszCmd = MSG_VENC_CROP_VIDEO;

				msg_video_crop_t video_crop_msg;
				video_crop_msg.crop_x = V_cropStartX;
				video_crop_msg.crop_y = V_cropStartY;
				video_crop_msg.crop_width = V_cropRequestW;
				video_crop_msg.crop_height = V_cropRequestH;

				send_msg(&msg_context, (uint8_t*)&video_crop_msg, sizeof(msg_video_crop_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);
				break;
			}
			if ((UNSET_INT != roi_enable) && (UNSET_INT != roi_win_idx) && 
				(UNSET_INT != roi_start_x) && (UNSET_INT != roi_start_y) && 
				(UNSET_INT != roi_end_x) && (UNSET_INT != roi_end_y) && 
				(UNSET_INT != roi_qp)) {
				msg_context.pszCmd = MSG_VENC_SET_ROI;

				msg_roi_t roi_msg;
				roi_msg.enable = roi_enable;
				roi_msg.window_idx = roi_win_idx;
				roi_msg.start_x = roi_start_x;
				roi_msg.start_y = roi_start_y;
				roi_msg.end_x = roi_end_x;
				roi_msg.end_y = roi_end_y;
				roi_msg.qp = roi_qp;
				
				send_msg(&msg_context, (uint8_t*)&roi_msg, sizeof(msg_roi_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);				
			}
			if (UNSET_INT != showfps) {
				msg_context.pszCmd = MSG_VENC_SHOW_FPS;
				send_msg(&msg_context, (uint8_t*)&showfps, sizeof(int));
			}

			break;
		}
		case CMD_SRC:
		{
			snprintf( host_name, NameLength, "source");
			msg_context.pszHost = host_name;
			if (UNSET_INT != O_osd_stream ) {
				msg_context.pszCmd = MSG_SRC_SET_OSD;

				msg_osd_t osd_msg;
				memset(&osd_msg, 0, sizeof(osd_msg));
				osd_msg.output_index = O_osd_stream;
				if(O_osd)
					snprintf( osd_msg.str, OSD_STR_SIZE, "%s", O_osd );
				send_msg(&msg_context, (uint8_t*)&osd_msg, sizeof(msg_osd_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);	
				if(O_osd)	
					free(O_osd);		
			}		
			if( (UNSET_INT != snapshotQP) || (NULL != snapshotPath) ) {
				msg_context.pszCmd = MSG_SRC_SET_SNAPSHOT;

				msg_snapshot_t snap_msg;
				memset(&snap_msg, 0, sizeof(snap_msg));
				snap_msg.jpeg_qp = snapshotQP;
				if(snapshotPath)
					snprintf( snap_msg.path, PATH_SIZE, "%s", snapshotPath );
				send_msg(&msg_context, (uint8_t*)&snap_msg, sizeof(msg_snapshot_t));
				if(snapshotPath)	
					free(snapshotPath);	
			}
			if ((UNSET_INT != snapshot_rs_info[0]) && (UNSET_INT != snapshot_rs_info[1]) ) {
				msg_context.pszCmd = MSG_SRC_GET_SNAPSHOT;

				msg_snapshot_rs_t snap_rs_msg;
				memset(&snap_rs_msg, 0, sizeof(snap_rs_msg));
				snap_rs_msg.rs_width = snapshot_rs_info[0];
				snap_rs_msg.rs_height = snapshot_rs_info[1];
				send_msg(&msg_context, (uint8_t*)&snap_rs_msg, sizeof(msg_snapshot_rs_t));
			}
			if ((UNSET_INT != MaskIFPEnable) && (UNSET_INT != MaskStartX) &&
				(UNSET_INT != MaskStartY) && (UNSET_INT != MaskRequestW) &&
				(UNSET_INT != MaskRequestH)) {
				
				msg_context.pszCmd = MSG_SRC_SET_IFP_PM;

				msg_video_pm_t pm_msg;
				pm_msg.enable = MaskIFPEnable;
				pm_msg.start_x = MaskStartX;
				pm_msg.start_y = MaskStartY;
				pm_msg.request_width = MaskRequestW;
				pm_msg.request_height = MaskRequestH;
	
				send_msg(&msg_context, (uint8_t*)&pm_msg, sizeof(msg_video_pm_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);
			}
			if ((UNSET_INT != MaskISPEnable) && (UNSET_INT != PolygonEdge)){

				msg_context.pszCmd = MSG_SRC_SET_ISP_PM;

				msg_video_pm_t pm_msg;
				pm_msg.enable = MaskISPEnable;
				pm_msg.polygon_edge = PolygonEdge;
				for(int i=0;i<PolygonEdge;i++) {
					pm_msg.points[i].dwX = points[i].dwX;
					pm_msg.points[i].dwY = points[i].dwY;
				}
				send_msg(&msg_context, (uint8_t*)&pm_msg, sizeof(msg_video_pm_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);
			}
			if (UNSET_INT != hdr_action) {
				msg_context.pszCmd = MSG_SRC_SET_HDR;
				send_msg(&msg_context, (uint8_t*)&hdr_action, sizeof(unsigned int));			
			}
			if (UNSET_INT != enableblack) {
				msg_context.pszCmd = "set_black";
				send_msg(&msg_context, (uint8_t*)&enableblack, sizeof(unsigned int));			
			}
			if (UNSET_INT != cal_write_file && UNSET_INT != cal_apply) {
				msg_context.pszCmd = MSG_SRC_CALIBRATION;
				msg_calibration_t cal_msg;
				cal_msg.write_file = cal_write_file;
				cal_msg.apply = cal_apply;
				send_msg(&msg_context, (uint8_t*)&cal_msg, sizeof(unsigned int));			
			}

			if ((UNSET_INT != focus_index) && (UNSET_INT != focus_enable) ) {
				msg_context.pszCmd = MSG_SET_FOCUS_OSD;

				msg_focus_t focus_msg;
				focus_msg.index = focus_index;
				focus_msg.enable = focus_enable;
	
				send_msg(&msg_context, (uint8_t*)&focus_msg, sizeof(msg_focus_t));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);
			}
			if (UNSET_INT != enable_focus_osd) {
				msg_context.pszCmd = MSG_EANBLE_FOCUS_OSD;

				int bEnable = enable_focus_osd;
				printf("[streamer_msg_sender] Sent %s cmd, Enable = %d.\n", msg_context.pszCmd, bEnable);
				send_msg(&msg_context, (uint8_t*)&bEnable, sizeof(int));
			}
			if (UNSET_INT != tIspEe.bEnable) {
				msg_context.pszCmd = MSG_SRC_ISPEE;
				send_msg(&msg_context, (uint8_t*)&tIspEe, sizeof(VMF_ISP_EE_CONFIG_T));
			}
			if ((UNSET_INT != resume_ae_stable) && (UNSET_INT != resume_skip_frame)) {
				msg_context.pszCmd = MSG_SRC_RESUME_CTRL;
				VMF_VSRC_RESUME_CONTROL_T tResumeCtrl;
				tResumeCtrl.dwResumeAeStable = resume_ae_stable;
				tResumeCtrl.dwResumeSkipFrames = resume_skip_frame;
				send_msg(&msg_context, (uint8_t*)&tResumeCtrl, sizeof(VMF_VSRC_RESUME_CONTROL_T));
			}
			if (UNSET_INT != resume_debug_yuv) {
				msg_context.pszCmd = MSG_SRC_RESUME_DEBUG;
				send_msg(&msg_context, (uint8_t*)&resume_debug_yuv, sizeof(int));
			}
			break;
		}
		case CMD_EIS:
		{
			snprintf(host_name, NameLength, "eis");
			msg_context.pszHost = host_name;
			if (UNSET_INT != E_eisEnable) {
				msg_context.pszCmd = MSG_EIS_ENABLE;
				msg_adj_t eis_msg;
				eis_msg.enable = E_eisEnable;
				send_msg(&msg_context, (uint8_t*)&eis_msg, sizeof(msg_adj_t));
			}
			if (UNSET_INT != eis_boundary) {
				msg_context.pszCmd = MSG_EIS_BOUNDARY_CHK;
				send_msg(&msg_context, (uint8_t*)&eis_boundary, sizeof(eis_boundary));
			}
			if (FLT_MAX != eis_pr) {
				msg_context.pszCmd = MSG_EIS_PREDICT_RATIO;
				send_msg(&msg_context, (uint8_t*)&eis_pr, sizeof(eis_pr));
			}
			if (UNSET_INT != sdwShowEisInfo) {
				msg_context.pszCmd = MSG_EIS_SHOW_INFO;

				send_msg(&msg_context, (uint8_t*)&sdwShowEisInfo, sizeof(sdwShowEisInfo));
				printf("[streamer_msg_sender] Sent %s cmd.\n", msg_context.pszCmd);
			}
		}
		default:
			break;
	}

	return 0;
}

