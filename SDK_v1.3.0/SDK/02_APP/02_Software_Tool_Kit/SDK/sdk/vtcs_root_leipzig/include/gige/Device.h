/* @file           Device.h
 * @brief          Virtual function of device
 *
 * @note
 *
 * @warning
 */

#ifndef _DEVICE_H
#define _DEVICE_H

#if defined __WIN32 || defined __WIN64 || defined WIN32 || defined WIN64
#define WINDOWS
#endif

#include "stdint.h"
#include <stdlib.h>
#include "Inc/MVErrorDefine.h"
#include "Inc/MVGigEVisionDeviceDefine.h"

struct vatics_streamer_info
{
        //Stream info
	uint32_t _nWidth;
	uint32_t _nHeight;
	std::string _strSsmPinName;
	std::string _strSsmPinName2BytesY;
};

class Device
{
    public:
	typedef unsigned char* virtual_addr_t;

    public:
	Device() {};
	virtual ~Device() {};

	virtual const MvCamCtrl::MV_CC_DEVICE_INFO* GetDeviceInfo() = 0;
	virtual void SetDeviceInfoIP(MvCamCtrl::MV_CC_DEVICE_INFO* ptDeviceInfo, uint32_t dwSetIp, uint32_t dwSetNetMask, uint32_t dwSetGateWay) = 0;

	virtual int GetReg(virtual_addr_t RegAddr, uint32_t& Data) = 0;
	virtual uint32_t GetReg(virtual_addr_t RegAddr) = 0;
	virtual int SetReg(virtual_addr_t RegAddr, const uint32_t Data) = 0;
	virtual int GetMem(virtual_addr_t MemAddr, void* Data, const size_t Count) = 0;
	virtual int SetMem(virtual_addr_t MemAddr, const void* Data, const size_t Count) = 0;

	virtual void setLocalIP(uint32_t ip, uint32_t netMask, uint32_t gateWay) = 0;
	virtual uint32_t GetDefaultIP() = 0;
	virtual uint32_t GetDefaultNetMask() = 0;
	virtual uint32_t GetDefaultGateWay() = 0;
	virtual uint32_t GetREGStreamChannelPort0() = 0;
	virtual uint32_t GetAcquisitionState() = 0;
	virtual void SetAcquisitionState(uint32_t state) = 0;
	virtual uint32_t GetAcquisitionMode() = 0;
	virtual void SetTriggerFrequency(double frequency) = 0;
	virtual uint32_t GetControlChannelPrivilege() = 0;
	virtual void SetControlChannelPrivilege(uint32_t privilege) = 0;
	virtual uint32_t GetGVCPConfiguration() = 0;
	virtual uint32_t GetPayload() = 0;
	virtual uint32_t GetHeartbeatTimeout() = 0;
	virtual uint32_t GetGVCPCapability() = 0;
	virtual uint32_t GetPixelFormat() = 0;

	virtual void setPacketResend(bool isResend, uint16_t blockId, uint32_t firstPacketId, uint32_t lastPacketId) = 0;
	virtual void setPacketResend(bool isResend, uint32_t blockIdHigh, uint32_t blockIdLow, uint32_t firstPacketId, uint32_t lastPacketId) = 0;

	virtual uint32_t getPRResendNumber() = 0;
	virtual uint16_t getPRBlockId() = 0;
	virtual uint32_t getPRBlockIdHigh() = 0;
	virtual uint32_t getPRBlockIdLow() = 0;
	virtual uint32_t getPRFirstPacketId() = 0;
	virtual uint32_t getPRLastPacketId() = 0;

	virtual bool IsResend() = 0;
	virtual bool IsCancel() = 0;

	virtual void Lock() = 0;
	virtual void Unlock() = 0;

	virtual void UpdateTimestamp() = 0;
	virtual void ResetTimestamp() = 0;
};


#endif /* _DEVICE_H */
