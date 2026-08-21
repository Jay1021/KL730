/* @file           DeviceGVSP.h
 * @brief          DeviceGVSP
 */

#ifndef _DEVICEGVSP_H
#define _DEVICEGVSP_H

//#define MV_GIGEVISION_MAJOR_VERSION 2
//#define GVSP_PACKET_MAX_SIZE        64000

#include "GVSPBase.h"
#if 0
#include "stdint.h"
#include <string>
#include <iostream>

#include "Socket/Socket.h"
#include "Inc/color_print/color_print.h"

#include "Inc/MVErrorDefine.h"
#include "Inc/MVGigEVisionGVCPDefine.h"
#include "Inc/MVGigEVisionGVSPDefine.h"
#include "Inc/MVGigEVisionGVCPRegisterDefine.h"
#include "Inc/MVGigEVisionPixelFormatDefine.h"
#include "MV_CrossPlatform/MV_CrossPlatform.h"

#include "Device.h"
#include "StreamConverter.h"
#endif

class DeviceGVSP : public GVSPBase
{
    public:
	DeviceGVSP(Device* pDev, StreamConverter* pStrm);
	virtual ~DeviceGVSP();

	// No copying allowed
	DeviceGVSP(const DeviceGVSP&);
	void operator=(const DeviceGVSP&);
	static ThreadReturnType MV_STDCALL HandlingStreamPacket(void* Arg);

	// The payload type of GVSP packet
	typedef enum _GVSP_PACKET_PAYLOAD_TYPE_
	{
		GVSP_PT_UNCOMPRESSED_IMAGE          = 0x0001,
		GVSP_PT_RAW_DATA                    = 0x0002,
		GVSP_PT_FILE                        = 0x0003,
		GVSP_PT_CHUNK_DATA                  = 0x0004,
		GVSP_PT_CHUNK_DATA_EX               = 0x0005,
		GVSP_PT_JPEG                        = 0x0006,   // ITU-T Rec. T.81 defined jpeg type
		GVSP_PT_JPEG2000                    = 0x0007,   // ITU-T Rec. T.800 defined jpeg type
		GVSP_PT_H264                        = 0x0008,   // ITU-T Rec. H.264
		GVSP_PT_MULTI_IMAGE                 = 0x0009,

		// Set bit1 = 1 represent Extend define.
		GVSP_PT_UNCOMPRESSED_IMAGE_EX       = 0x4001,
		GVSP_PT_RAW_DATA_EX                 = 0x4002,
		GVSP_PT_FILE_EX                     = 0x4003,
		GVSP_PT_JPEG_EX                     = 0x4006,
		GVSP_PT_JPEG2000_EX                 = 0x4007,
		GVSP_PT_H264_EX                     = 0x4008,
		GVSP_PT_MULTI_IMAGE_EX              = 0x4009,

		// [0x8000, 0xffff]×Ô¶¨Òå

	} GVSP_PACKET_PAYLOAD_TYPE;

    private:
	ThreadReturnType handlePacketResend(DeviceGVSP* pDeviceGvsp, size_t nPerDataSize);
	uint32_t PacketLeader(uint32_t nSizeX, uint32_t nSizeY,
	                      GVSP_PACKET_PAYLOAD_TYPE PayloadType = GVSP_PT_UNCOMPRESSED_IMAGE,
	                      int nPixelFmt = MV_GVSP_PIX_MONO8);
	uint32_t PacketPayload(Device::virtual_addr_t pCurData, size_t nDataSize);
	uint32_t PacketTrailer(uint32_t nSizeY, GVSP_PACKET_PAYLOAD_TYPE PayloadType = GVSP_PT_UNCOMPRESSED_IMAGE);

	uint32_t PacketPayloadResend(Device::virtual_addr_t pCurData, uint32_t resendblockIdHigh, uint32_t resendblockIdLow, uint32_t resendPacketId, size_t nDataSize);
	uint32_t PacketResendError(uint32_t resendblockIdHigh, uint32_t resendblockIdLow, uint32_t resendPacketIdFirst, uint32_t resendPacketIdLast);

    private:
	char				_bEI;
	uint32_t			_nBlockIdHigh;
	uint32_t			_nBlockIdLow;
};

#endif /* _DEVICEGVSP_H */
