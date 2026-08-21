/****************************************************************************************************
 *
 * MvErrorDefine.h
 *
 ***************************************************************************************************/

#ifndef _MV_ERROR_DEFINE_H_
#define _MV_ERROR_DEFINE_H_

#define MV_OK                   0           // Success
#define MV_E_HANDLE             0x80000000  // Error or invalid handling
#define MV_E_SUPPORT            0x80000001  // Not support function
#define MV_E_BUFOVER            0x80000002  // Buffer is full
#define MV_E_CALLORDER          0x80000003  // The order of function called failed
#define MV_E_PARAMETER          0x80000004  // Error parameter
#define MV_E_RESOURCE           0x80000006  // Resource applied failed
#define MV_E_NETER              0x80000007  // Networl related error
#define MV_E_NODATA             0x80000008  // No data
#define MV_E_PRECONDITION       0x80000009  // Precondition error or envorinment has been changed.
#define MV_E_PACKET             0x80000080  // Network packet error
#define MV_E_SYS                0x80000081  // System error

// GenICam Series Error
#define MV_E_GC_GENERIC         0x80000100  // Generic error
#define MV_E_GC_ARGUMENT        0x80000101  // Invalid argument
#define MV_E_GC_RANGE           0x80000102  // Out of range
#define MV_E_GC_PROPERTY        0x80000103  // Property error
#define MV_E_GC_RUNTIME         0x80000104  // Runtime error
#define MV_E_GC_LOGICAL         0x80000105  // Logical error
#define MV_E_GC_ACCESS          0x80000106  // access privilege error
#define MV_E_GC_TIMEOUT         0x80000107  // Time out
#define MV_E_GC_DYNAMICCAST     0x80000108  // Dynamic cast error

//GEV_STATUS Error Code
#define MV_E_NOT_IMPLEMENTED    0x800000A1  // Command is not supported by device
#define MV_E_INVALID_ADDRESS    0x800000A2  // Target address is not exist
#define MV_E_WRITE_PROTECT      0x800000A3  // Target addres is write protect
#define MV_E_ACCESS_DENIED      0x800000A4  // Access denied
#define MV_E_BUSY               0x800000A5  // Device is busy, or network has already disconnect
#define MV_E_UNKNOW             0x800000ff  // Unknown error

#define MV_E_UPG_FILE_MISMATCH     0x80000210 // Upgrade file is mismatch
#define MV_E_UPG_LANGUAGE_MISMATCH 0x80000211 // Upgrade language is mismatch
#define MV_E_UPG_CONFLICT          0x80000212 // Upgrade conflict (e.g. Ask for upgrade when device is upgrading)
#define MV_E_UPG_INNER_ERR         0x80000213 // Upgrade when inner error happened

#endif //_MV_ERROR_DEFINE_H_
