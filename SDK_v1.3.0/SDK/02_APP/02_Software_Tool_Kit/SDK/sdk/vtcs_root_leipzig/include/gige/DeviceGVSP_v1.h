/* @file           DeviceGVSP_v1.h
 * @brief          DeviceGVSP_v1
 */

#ifndef _DEVICEGVSP_V1_H
#define _DEVICEGVSP_V1_H

#include "GVSPBase.h"

class DeviceGVSPV1 : public GVSPBase
{
    public:
	DeviceGVSPV1(Device* pDev, StreamConverter* pStrm);
	virtual ~DeviceGVSPV1();

	// No copying allowed
	DeviceGVSPV1(const DeviceGVSPV1&);
	void operator=(const DeviceGVSPV1&);
	static ThreadReturnType MV_STDCALL HandlingStreamPacket(void* Arg);

	// The payload type of GVSP packet
	typedef enum _GVSP_PACKET_PAYLOAD_TYPE_V1_
	{
		GVSP_PT_UNCOMPRESSED_IMAGE	= 0x0001,
		GVSP_PT_RAW_DATA				= 0x0002,
		GVSP_PT_FILE					= 0x0003,
		GVSP_PT_CHUNK_DATA			= 0x0004,
		GVSP_PT_CHUNK_DATA_EX		= 0x0005,

		// [0x8000, 0xffff]

	} GVSP_PACKET_PAYLOAD_TYPE_V1;

    private:
	ThreadReturnType handlePacketResend(DeviceGVSPV1* pDeviceGvsp, size_t nPerDataSize);
	uint32_t PacketLeader(uint32_t nSizeX, uint32_t nSizeY,
	                      GVSP_PACKET_PAYLOAD_TYPE_V1 PayloadType = GVSP_PT_UNCOMPRESSED_IMAGE,
	                      int nPixelFmt = MV_GVSP_PIX_MONO8);
	uint32_t PacketPayload(Device::virtual_addr_t pCurData, size_t nDataSize);
	uint32_t PacketTrailer(uint32_t nSizeY, GVSP_PACKET_PAYLOAD_TYPE_V1 PayloadType = GVSP_PT_UNCOMPRESSED_IMAGE);
	uint32_t PacketPayloadResend(Device::virtual_addr_t pCurData, uint32_t resendblockId, uint32_t resendPacketId, size_t nDataSize);
	uint32_t PacketResendError(uint16_t resendblockId, uint32_t resendPacketId);

    private:
	uint16_t			_nBlockId;
	
};

#endif /* _DEVICEGVSP_V1_H */
