#ifndef _VIRTUALGEVCAM_H
#define _VIRTUALGEVCAM_H

#include "Inc/color_print/color_print.h"

#include "VirtualDevice.h"
#include "StreamConverter.h"
#include "DeviceGVCP.h"
#include "DeviceGVSP.h"
#include "DeviceGVSP_v1.h"

#define UPDATE_IP 0

class VirtualGEVCam
{
    public:
	VirtualGEVCam(const char* szInDataDir, const char* szXmlFileName, const char* szDeviceIni);
	virtual ~VirtualGEVCam();

	// No copying allowed
	VirtualGEVCam(const VirtualGEVCam&);
	void operator=(const VirtualGEVCam&);

	int Init();
	int Start();
	int Stop();
	int DeInit();

	GIGE_BUFFER_INPUT_CB_FUNC    fnGigEBufferInputCallBack;

    private:
	VirtualDevice                _VtDev;
	StreamConverter              _Strm;
	DeviceGVCP                   _Gvcp;
	GVSPBase*                   _pGvsp;
	void*                        _pThreadGvcp;
	void*                        _pThreadGvsp;
	void*                        _pThreadupdateIP;
	void*                        _pThreadCheckTime;

	// Color print
	cp_state_ptr   _cp;
};

#endif /* _VIRTUALGEVCAM_H */
