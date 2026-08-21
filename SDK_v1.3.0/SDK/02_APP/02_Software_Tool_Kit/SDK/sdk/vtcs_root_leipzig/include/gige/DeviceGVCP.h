/** @file           DeviceGVCP.h
 *  @brief          DeviceGVCP header
 *
 *  @note
 *
 *  @warning
 **/

#ifndef _DEVICEGVCP_H
#define _DEVICEGVCP_H

#if defined __WIN32 || defined __WIN64 || defined WIN32 || defined WIN64
#define WINDOWS
#endif

#include <string>
#include <iostream>
#include "Socket/Socket.h"
#include "Inc/color_print/color_print.h"

#include "Inc/MVErrorDefine.h"
#include "Inc/MVGigEVisionGVCPDefine.h"
#include "Inc/MVGigEVisionGVCPRegisterDefine.h"
#include "MV_CrossPlatform/MV_CrossPlatform.h"

#include "Device.h"
#include "RegisterRW.h"
#include "DeviceGVSP.h"

class DeviceGVCP
{
	public:
	DeviceGVCP(Device* pDev);
	virtual ~DeviceGVCP();

	// No copying allowed
	DeviceGVCP(const DeviceGVCP&);
	void operator=(const DeviceGVCP&);

	int Init(GVSPBase* deviceGVSP, int Port = MV_GVCP_PUBLIC_PORT);
	int DeInit();

	static ThreadReturnType MV_STDCALL HandlingControlPacket(void* Arg);

	static ThreadReturnType MV_STDCALL HandlingHeartBeat(void* Arg);

	// Heartbeat implementations
	void CloseControlChannel();
	void EnableHeartBeat();
	void DisableHeartBeat();
	void IsHeartBeatEnabled(bool &enabled);
	void UpdateHeartBeat();
	void ResetHeartBeat();
	
	private:
	int ReceiveMsg(unsigned int& nLen);
	int ExclusiveAccessHandle(unsigned short commandAckType);

	int ForceIPAck();
	int DiscoveryAck();
	unsigned int ReadRegAck();
	unsigned int WriteRegAck();
	int ReadMemAck();
	int WriteMemAck();
	int AccessDeniedAck(unsigned short commandAckType);
	int PacketResendHandle();
	int PrivilegeHandle(uint32_t dwRegisterAddress, uint32_t dwRegisterData);
	void CheckPixelFormatChanged(uint32_t currentPixelFormat);
	void GVCPSendingMessage(const char* pszCmd, void* pbyData);

    private:
	MVComponent::UDP     _UdpSkt;
	MVComponent::Address _From;
	char                 _cRecvData[MV_GVCP_MAX_MSG_LEN];
	unsigned int         _nLastAckId;
	RegisterRW*          _pRegisterRW;
	Device*              _pDevice;
	cp_state_ptr         _cp;
	unsigned int         nLostCount;
	GVSPBase*          _deviceGVSP;

	// Heartbeat implementations
	CMVMutex             _HeartBeatMutex;
	struct timeval       _tLastHeartBeatTime;
	bool                 _bHeartBeatEnabled;
};

#endif /* _DEVICEGVCP_H */
