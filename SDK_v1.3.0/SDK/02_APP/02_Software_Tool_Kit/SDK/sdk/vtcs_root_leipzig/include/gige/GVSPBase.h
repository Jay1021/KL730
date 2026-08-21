#ifndef _GVSPBASE_H
#define _GVSPBASE_H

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

class GVSPBase
{
	public:
		GVSPBase(Device* pDev, StreamConverter* pStrm);
		virtual ~GVSPBase() {};

		virtual int Init();
		virtual int DeInit();
		virtual int FireTestPacket(uint32_t dwPacketSize);
		static ThreadReturnType MV_STDCALL HandlingStreamPacket(void* Arg);
	protected:
		virtual int Start();
		//virtual ThreadReturnType handlePacketResend(DeviceGVSP* pDeviceGvsp, size_t nPerDataSize);
		//virtual uint32_t PacketLeader(uint32_t nSizeX, uint32_t nSizeY,
		//                      GVSP_PACKET_PAYLOAD_TYPE PayloadType, int nPixelFmt);
		//virtual uint32_t PacketPayload(Device::virtual_addr_t pCurData, size_t nDataSize);
		//virtual uint32_t PacketTrailer(uint32_t nSizeY, GVSP_PACKET_PAYLOAD_TYPE PayloadType);

		//virtual uint32_t PacketPayloadResend(Device::virtual_addr_t pCurData, uint32_t resendblockId, uint32_t resendPacketId, size_t nDataSize);
		//virtual uint32_t PacketResendError(uint16_t resendblockId, uint32_t resendPacketId);

		MVComponent::UDP     _UdpSkt;
		MVComponent::Address _Host;

		char				_cGvspPacket[100];	// Only Used for Packet leader and trailer
		uint32_t			_nPacketId;
		uint32_t			_nPacketSize;
		uint32_t			_nPacketDelay;
		uint32_t			_nPixelFormat;

		Device*			_pDevice;
		StreamConverter*	_pStrm;
		cp_state_ptr		_cp;
};

#endif /* _GVSPBASE_H */
