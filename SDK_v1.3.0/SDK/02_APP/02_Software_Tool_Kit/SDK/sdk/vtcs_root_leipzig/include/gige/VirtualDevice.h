/* @file           VirtualDevice.h
 * @brief          VirtualDevice
 *
 * @note
 *
 * @warning
 */

#ifndef _VIRTUALDEVICE_H
#define _VIRTUALDEVICE_H

#if defined __WIN32 || defined __WIN64 || defined WIN32 || defined WIN64
#define WINDOWS
#endif

#include <queue>
#include <string.h>
#include "stdint.h"
//#include <stdint.h>
//#include <string>
#include "Inc/Iniparser/ini.h"
#include "Inc/color_print/color_print.h"
#include "Inc/MVErrorDefine.h"
#include "Inc/MVGigEVisionDeviceDefine.h"
#include "Inc/MVGigEVisionGVCPDefine.h"
#include "Inc/MVGigEVisionGVCPRegisterDefine.h"
#include "MV_CrossPlatform/MV_CrossPlatform.h"

#include "Device.h"

#define MV_GEV_BOOTSTRAP_REG_SIZE 0xA000
#define MV_GEV_REG_MEMORY_SIZE    (1 << 20)  // 1MB

#define MV_GEV_XML_FILE_MAX_SIZE  (1 << 20)  // 1MB
#define MV_GEV_XML_URL_LEN        512

// TODO: from XML
#define REG_XML_Width_RegAddr             				0x100
#define REG_XML_Height_RegAddr           				0x104
#define REG_XML_Sendor_Width_RegAddr             		0x11c
#define REG_XML_Sendor_Height_RegAddr           		0x118
#define REG_XML_Binning_Horizontal_RegAddr			0x108
#define REG_XML_Binning_Vertical_RegAddr			0x10c
#define REG_XML_OffsetX_RegAddr           				0x130
#define REG_XML_OffsetY_RegAddr           				0x134
#define REG_XML_Pixel_Format_RegAddr				0x128
#define REG_XML_Acquisition_Command_RegAddr		0x124
#define REG_XML_Acquisition_Mode_RegAddr			0x12c
#define REG_XML_GevSCPSPacketSize_RegAddr			0x140
#define REG_XML_Acquisition_Frame_Count_RegAddr	0x144

class VirtualDevice : public Device
{
    public:
	VirtualDevice(const char* szXmlFileName, const char* szDeviceIni);
	virtual ~VirtualDevice();

	// No copying allowed
	VirtualDevice(const VirtualDevice&);
	void operator=(const VirtualDevice&);

	int Init();
	int DeInit();
	int UpdateIP();

	const MvCamCtrl::MV_CC_DEVICE_INFO* GetDeviceInfo();
	short GetMajorVersion();
	void SetDeviceInfoIP(MvCamCtrl::MV_CC_DEVICE_INFO* ptDeviceInfo, uint32_t dwSetIp, uint32_t dwSetNetMask, uint32_t dwSetGateWay);

	int GetReg(virtual_addr_t RegAddr, uint32_t& Data);
	uint32_t GetReg(virtual_addr_t RegAddr);
	int SetReg(virtual_addr_t RegAddr, const uint32_t Data);
	int GetMem(virtual_addr_t MemAddr, void* Data, const size_t Count);
	int SetMem(virtual_addr_t MemAddr, const void* Data, const size_t Count);

	void setLocalIP(uint32_t ip, uint32_t netMask, uint32_t gateWay);
	uint32_t GetDefaultIP();
	uint32_t GetDefaultNetMask();
	uint32_t GetDefaultGateWay();
	uint32_t GetREGStreamChannelPort0();
	uint32_t GetAcquisitionState();
	void SetAcquisitionState(uint32_t state);
	uint32_t GetAcquisitionMode();
	void SetTriggerFrequency(double frequency);
	uint32_t GetControlChannelPrivilege();
	void SetControlChannelPrivilege(uint32_t privilege);
	uint32_t GetGVCPConfiguration();
	uint32_t GetPayload();
	uint32_t GetHeartbeatTimeout();
	uint32_t GetGVCPCapability();
	uint32_t GetPixelFormat();

	// implementations for packet resend
	void setPacketResend(bool isResend, uint16_t blockId, uint32_t firstPacketId, uint32_t lastPacketId);
	void setPacketResend(bool isResend, uint32_t blockIdHigh, uint32_t blockIdLow, uint32_t firstPacketId, uint32_t lastPacketId);

	uint32_t getPRResendNumber();
	uint16_t getPRBlockId();
	uint32_t getPRBlockIdHigh();
	uint32_t getPRBlockIdLow();
	uint32_t getPRFirstPacketId();
	uint32_t getPRLastPacketId();

	bool IsResend();
	bool IsCancel();

	void Lock();
	void Unlock();

	void Stop();
	void GetStreamerInfo(vatics_streamer_info* info);

	// Time stamp
	void UpdateTimestamp();
	void ResetTimestamp();

    private:
	int InitVtMem();

    private:
	bool                         _bCancel;

	// resend
	bool				_bResend;
	bool				_bResendEI;
	uint32_t			_nResendNumber;
	std::queue<uint16_t>	_BlockId;
	std::queue<uint32_t>	_BlockIdHigh;
	std::queue<uint32_t>	_BlockIdLow;
	std::queue<uint32_t>	_FirstPacketId;
	std::queue<uint32_t>	_LastPacketId;
	CMVMutex       	_ResendBufMutex;

	MvCamCtrl::MV_CC_DEVICE_INFO _DeviceInfo;
	std::string                  _strXmlFileName;
	uint32_t                     _nXmlFileSize;

	double                       _fTriggerFrequency;  // TODO

	// First setting ip, netmask and gateway. Recover to these settings while network restarting.
	uint32_t default_IP;
	uint32_t default_NetMask;
	uint32_t default_GateWay;

	// Virtual things
	std::string    _strDeviceBinFilename;
	INI::Parser    _iniDeviceInfo;

	virtual_addr_t _pVtMem;
	uint32_t       _VtMemSize;

	// Color print
	cp_state_ptr   _cp;

	// Time stamp
	CMVMutex             _TimeStampMutex;
};

#endif /* _VIRTUALDEVICE_H */
