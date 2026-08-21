/* @file           StreamConverter.h
 * @copyright      Vatics Co., Ltd. All Right Reserved.
 * @brief          StreamConverter
 *
 * @note
 *
 * @warning
 */

#ifndef _STREAMCONVERTER_H
#define _STREAMCONVERTER_H

#include "stdint.h"
#include <string>
#include "Inc/MVErrorDefine.h"
#include "Inc/MVGigEVisionPixelFormatDefine.h"
#include "MV_CrossPlatform/MV_CrossPlatform.h"
#include "Device.h"
#include <dirent.h>
#include "sync_shared_memory.h"

#define IMAGE_FILE_MAX_SIZE 4 << 20  // 4MB
#define GIGEMSG	"GigeUpdate"
#define GIGE_MSG_PIXELFORMAT	"GigeFormat"

typedef void (*GIGE_BUFFER_INPUT_CB_FUNC) (unsigned char* pBuffer);

class StreamConverter
{
    public:
	typedef unsigned int PixelFormats;

    public:
	StreamConverter(const std::string strDirName);
	virtual ~StreamConverter();

	int Init(vatics_streamer_info* strinfo);
	int ChangePixelFormat(uint32_t currentPixelFormat, uint32_t askedPixelFormat);
	int DeInit();

	int GetNextFrame();
	void GetImageData(Device::virtual_addr_t& pData, size_t& nLen, uint32_t& nSizeX, uint32_t& nSizeY, PixelFormats OutFmt = MV_GVSP_PIX_MONO8);
	std::string GetCurrentFileName();
	int UpdateImageDataPreserveOne(Device::virtual_addr_t& pData);
	void GetCurrentData(Device::virtual_addr_t& pData, size_t& nLen);
	void GetCurrentBakData(Device::virtual_addr_t& pData, size_t& nLen);
	GIGE_BUFFER_INPUT_CB_FUNC       fnGigEBufferInputCallBack;

	void Lock();
	void Unlock();

    private:
	int FindDirectory();
	int FindArchive();
	int UpdateImageData();

    private:
	void*          _hFindDir;
	void*          _hFindArch;
	DIR*		_FindFileDataDir;
	DIR*		_FindFileDataArch;
	std::string     _strRootDir;
	std::string     _strCurDirName;
	std::string     _strCurArchName;
	vatics_streamer_info	_vsInfo;

	PixelFormats    _OutFmt;

	uint32_t    _nFrameId;
	double      _fTriggerFrequency;  // TODO

	CMVMutex       _BufMutex;
	unsigned char* _pStreamBuffer;
	unsigned char* _pImageData;
	unsigned char* _pImageDataBak;
	size_t         _nImageLen;
	uint32_t       _nSizeX;
	uint32_t       _nSizeY;
	uint32_t       _nFormat;
	SSM_HANDLE_T*  _SsmHandle;
	SSM_BUFFER_T   _SsmBuf;
};

#endif /* _STREAMCONVERTER_H */
