/** @file           DeviceGVCP.h
 *  @copyright      Vatics Co., Ltd. All Right Reserved.
 *  @brief          Register R/W control
 *  @date           2018-08-23
 *  @note
 *
 *  @warning
 **/

#ifndef _REGISTERRW_H
#define _REGISTERRW_H

#if defined __WIN32 || defined __WIN64 || defined WIN32 || defined WIN64
#define WINDOWS
#endif

#include <string>
#include <iostream>
#include <map>
#include <cassert>

#define MAX_REGS 128

typedef enum
{
	REG_ACCESS_TYPE_RO = 1,
	REG_ACCESS_TYPE_WO = 2,
	REG_ACCESS_TYPE_RW = 3,
} REG_ACCESS_TYPE;

typedef enum
{
	REG_ERROR_UNKNOWN = -1,
	REG_ERROR_OK = 0,
	REG_ERROR_INVALID_PARAM,
	REG_ERROR_ALREADY_EXISTS,
} REG_ERROR;

typedef struct
{
	const char* strName;
	REG_ACCESS_TYPE nPermission;
	unsigned int nLengthInBytes;
} RegDescriptor;

typedef std::map<unsigned int, RegDescriptor*> RWMAP;

class RegisterRW
{
    public:
	RegisterRW();
	virtual ~RegisterRW();
	REG_ACCESS_TYPE GetAccessType(unsigned char* pbyRegAddress);
	void GetName(unsigned char* pbyRegAddress, std::string& strName);
	REG_ERROR InsertType(int count, unsigned int nRegAddr, const char* strName, REG_ACCESS_TYPE nPermission, unsigned int nLengthInBytes);
    private:
	RegDescriptor _tRegisterDescriptors[MAX_REGS];
	RWMAP _mapRWRegister;
};

#endif /* _REGISTERRW_H */
