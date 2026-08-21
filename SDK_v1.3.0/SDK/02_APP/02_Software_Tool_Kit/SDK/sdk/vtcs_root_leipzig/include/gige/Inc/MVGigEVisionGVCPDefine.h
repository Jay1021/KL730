/*	@file		MVGiGEVisionGVCPRegister.h
 *	@brief	GVCP define header file
 **/

#ifndef __MV_GVCP_DEFINE_H__
#define __MV_GVCP_DEFINE_H__

/*************************************************************
 * Message and command define [0, 0x7FFD] is preserved by GigE Vision
 *************************************************************/

// Discovery Protocol Control
#define MV_GEV_DISCOVERY_CMD			0x0002
#define MV_GEV_DISCOVERY_ACK			0x0003
#define MV_GEV_FORCEIP_CMD			0x0004
#define MV_GEV_FORCEIP_ACK				0x0005
// Streaming Protocol Control
#define MV_GEV_PACKETRESEND_CMD		0x0040
#define MV_GEV_PACKETRESEND_INVALID	0x0041
// Device Memory Access
#define MV_GEV_READREG_CMD			0x0080
#define MV_GEV_READREG_ACK			0x0081
#define MV_GEV_WRITEREG_CMD			0x0082
#define MV_GEV_WRITEREG_ACK			0x0083
#define MV_GEV_READMEM_CMD			0x0084
#define MV_GEV_READMEM_ACK			0x0085
#define MV_GEV_WRITEMEM_CMD			0x0086
#define MV_GEV_WRITEMEM_ACK			0x0087
#define MV_GEV_PENDING_ACK			0x0089
// Asynchronous Events
#define MV_GEV_EVENT_CMD				0x00C0
#define MV_GEV_EVENT_ACK				0x00C1
#define MV_GEV_EVENTDATA_CMD			0x00C2
#define MV_GEV_EVENTDATA_ACK			0x00C3
// Miscellaneous
#define MV_GEV_ACTION_CMD				0x0100
#define MV_GEV_ACTION_ACK				0x0101


/********************************************************************
 *      Standard Status Codes
 ********************************************************************/
#define MV_GEV_STATUS_SUCCESS						0x0000  // Command executed successfully
#define MV_GEV_STATUS_PACKET_RESEND				0x0100  // Only applies to packet being resent
#define MV_GEV_STATUS_NOT_IMPLEMENTED			0x8001  // Command is not supported by the device
#define MV_GEV_STATUS_INVALID_PARAMETER			0x8002  // At least one parameter provided in the command is invalid (or out of range) for the device
#define MV_GEV_STATUS_INVALID_ADDRESS			0x8003  // An attempt was made to access a non-existent address space location
#define MV_GEV_STATUS_WRITE_PROTECT				0x8004  // The addressed register cannot be written to
#define MV_GEV_STATUS_BAD_ALIGNMENT				0x8005  // A badly aligned address offset or data size was specified
#define MV_GEV_STATUS_ACCESS_DENIED				0x8006  // An attempt was made to access an address location which is currently/momentary not accessible
#define MV_GEV_STATUS_BUSY						0x8007  // A required resource to service the request is not currently available
#define MV_GEV_STATUS_DEPRECATED_0				0x8008  // (Not used starting from GigE Ver 2.0) Consult GigE Vision 1.2 for a derailed list
#define MV_GEV_STATUS_DEPRECATED_1				0x8009  // (Not used starting from GigE Ver 2.0) Consult GigE Vision 1.2 for a derailed list
#define MV_GEV_STATUS_DEPRECATED_2				0x800A  // (Not used starting from GigE Ver 2.0) Consult GigE Vision 1.2 for a derailed list
#define MV_GEV_STATUS_DEPRECATED_3				0x800B  // (Not used starting from GigE Ver 2.0) Consult GigE Vision 1.2 for a derailed list
#define MV_GEV_STATUS_PACKET_UNAVAILABLE		0x800C  // The requested packet is not available anymore
#define MV_GEV_STATUS_DATA_OVERRUN				0x800D  // Internal memory of GVSP transmitter overrun. (Typically for image acquisition)
#define MV_GEV_STATUS_INVALID_HEADER				0x800E  // The message header is not valid. Some of its fields do not match the specification
#define MV_GEV_STATUS_DEPRECATED_4				0x800F  // (Not used starting from GigE Ver 2.0) Consult GigE Vision 1.2 for a derailed list
#define MV_GEV_STATUS_PACKET_NOT_YET_AVAILABLE	0x8010  // The requested packet has not yet been acquired
#define MV_GEV_STATUS_PACKET_AND_PREV_REMOVED_FROM_MEMORY   0x8011  // The requested packet and all previous ones are not available anymore and have been discarded from the GVSP transmitter memory
#define MV_GEV_STATUS_PACKET_REMOVED_FROM_MEMORY	0x8012  // The requested packet is not available anymore and have been discarded from the GVSP transmitter memory
#define MV_GEV_STATUS_NO_REF_TIME				0x8013  // The device is not synchronized to a master clock to be used as time reference
#define MV_GEV_STATUS_PACKET_TEMPORARILY_UNAVAILABLE	0x8014  // The packet cannot be resent at the moment due to temporary bandwidth issues and should be requested again in the future
#define MV_GEV_STATUS_OVERFLOW					0x8015  // A device queue or packet data has overflowed. Typically used when Scheduled Action Commands queue is full and cannot take the addition request
#define MV_GEV_STATUS_ACTION_LATE				0x8016  // The requested scheduled action command was requested at a time that is already past. Only available starting with GEV 2.0 when an action_time is specified
#define MV_GEV_STATUS_ERROR						0x8FFF  // Generic error. Try to avoid and use a more descriptive status code from list above

/*The IETF has attributed port number 3956 as the standard GVCP port*/
#define MV_GVCP_PUBLIC_PORT             3956
/*The GVCP header provides an 8-bit field containing the hexadecimal key value 0x42. This enables devices and applications to identify GVCP packets.*/
#define MV_GVCP_CMD_KEY_VALUE           0x42

#define MV_GVCP_CMD_FLAG_NEED_ACK       0x01   //see Figure 15-1: Command Message Header
#define MV_GVCP_CMD_FLAG_BROADCAST_ACK  0x10   //see Figure 16-3: FORCEIP_CMD Message
#define MV_GVCP_CMD_FLAG_EXTEND_ID      0x10   //see Figure 16-13: PACKETRESEND_CMD Message
#define MV_GVCP_CMD_FLAG_ACTION_TIME    0x80   //see Figure 16-17: ACTION_CMD Message


/********************************************************************
 *      GVSP Register Capability Define (0x92C)
 ********************************************************************/
typedef enum
{
	REG_GVSP_CAPABILITY_SP = (1 << 31),	// SCSPx_supported. Indicates the SCSPx registers are available for all supported stream channels.
	REG_GVSP_CAPABILITY_LB = (1 << 30)	// Indicates this GVSP transmitter or receiver can support 16-bit block_id.
} REG_GVSPCapability_Element;

/********************************************************************
 *      GVCP Register Capability Define (0x934)
 ********************************************************************/
typedef enum
{
	REG_GVCP_CAPABILITY_UN = (1<<31),		// user_defined-name. User-defined name register is supported.
	REG_GVCP_CAPABILITY_SN = (1<<30),		// serial_number. Serial number register is supported.
	REG_GVCP_CAPABILITY_HD = (1<<29),		// heartbeat_disable. Heartbeat can be disabled.
	REG_GVCP_CAPABILITY_LS = (1<<28),		// link_speed_register. Link Speed registers are supported.
	REG_GVCP_CAPABILITY_CAP = (1<<27),	// CCP_application_port_IP_register. CCP Application Port and IP address registers are supported
	REG_GVCP_CAPABILITY_MT = (1<<26),		// manifest_table. Manifest Table is supported. When supported, the application must use the Manifest Table to retrieve the XML device description file.
	REG_GVCP_CAPABILITY_TD = (1<<25),		// test_data. Test packet is filled with data from the LFSR generator.
	REG_GVCP_CAPABILITY_DD = (1<<24),		// discovery_ACK_delay. Discovery ACK Delay register is supported.
	REG_GVCP_CAPABILITY_WD = (1<<23),		// writable_discovery_ACK_delay. When Discovery ACK Delay register is supported, this bit indicates that the application can write it. If this bit is 0, the register is read-only.
	REG_GVCP_CAPABILITY_ES = (1<<22),		// extended_status_code_for_1_1. Support generation of extended status codes introduced in specification 1.1
	REG_GVCP_CAPABILITY_PAS = (1<<21),	// primary_application_switchover. Primary application switchover capability is supported.
	REG_GVCP_CAPABILITY_UA = (1<<20),		// unconditional_ACTION. Unconditional ACTION_CMD is supported (i.e. ACTION_CMD are processed when the primary control channel is closed).
	REG_GVCP_CAPABILITY_PTP = (1<<19),	// IEEE1588_support. Support for IEEE 1588 PTP.
	REG_GVCP_CAPABILITY_ES2 = (1<<18),	// extended_status_code_for_2_0. Support generation of extended status codes introduced in specification 2.0
	REG_GVCP_CAPABILITY_SAC = (1<<17),	// scheduled_action_command. Scheduled Action Commands are supported. When this bit is set, this also indicates that the Scheduled Action Command Queue Size register is present.

	// Reserved between (1<<16)~(1<<5)

	REG_GVCP_CAPABILITY_A = (1<<6),		// ACTION. ACTION_CMD and ACTION_ACK are supported.
	REG_GVCP_CAPABILITY_PA = (1<<5),		// PENDING_ACK. PENDING_ACK is supported.
	REG_GVCP_CAPABILITY_ED = (1<<4),		// EVENTDATA. EVENTDATA_CMD and EVENTDATA_ACK are supported.
	REG_GVCP_CAPABILITY_E = (1<<3),		// EVENT. EVENT_CMD and EVENT_ACK are supported.
	REG_GVCP_CAPABILITY_PR = (1<<2),		// PACKETRESEND. PACKETRESEND_CMD is supported.
	REG_GVCP_CAPABILITY_W = (1<<1),		// WRITEMEM. WRITEMEM_CMD and WRITEMEM_ACK are supported.
	REG_GVCP_CAPABILITY_C = (1<<0)		// concatenation. Multiple operations in a single message are supported.
} REG_GVCPCapability_Element;

/********************************************************************
 *      GVCP Timestamp Control Register Define (0x944)
 ********************************************************************/
typedef enum
{
	REG_TS_CTRL_L = (1 << 1),		// Timestamp latch. Latch current timestamp counter into Timestamp Value register at address 0x0948.
	REG_TS_CTRL_R = (1 << 0),		// Timestamp reset. Reset timestamp 64-bit counter to 0. It is not possible to reset the timestamp when operating with an IEEE 1588 disciplined clock.
} REG_TimestampControl_Element;

/********************************************************************
 *      GVCP Configuration Register Define (0x954)
 ********************************************************************/
typedef enum
{
	REG_GVCP_CONF_HD = (1 << 0)		// heartbeat_disable. Disable heartbeat. Only available when heartbeat_disable capability bit of the GVCP Capability register is set.
} REG_GVCPConfiguration_Element;

/********************************************************************
 *      Control Channer Privilege Register Define (0xA00)
 ********************************************************************/
typedef enum
{
	REG_CCP_EA = (1 << 0),		// exclusive_access. The application writing a 1 to this bit requests exclusive access to the device.
	REG_CCP_CA = (1 << 1)		// control_access. The application writing a 1 to this bit requests control access to the device.
} REG_CCP_Element;

/************************************************************************
 *                 see Table 8-1: GVCP Packet Header Size
 * IP header (options not allowed)        20
 * UDP header                             8
 * GVCP header                            8
 * Max. GVCP payload                      540
 * Total                                  576
 ************************************************************************/
#define MV_IP_HEADER_LEN                20
#define MV_UDP_HEADER_LEN               8
/*576-20(IP HEADER)-8(UDP HEADER)-8(GVCP HEADER)*/
#define MV_GVCP_MAX_PAYLOAD_LEN         540
/*576-20(IP HEADER)-8(UDP HEADER)*/
#define MV_GVCP_MAX_MSG_LEN             548
/*[R-044c] Applications and devices MUST send GVCP packets containing at most 576 bytes*/
#define MV_GVCP_PACKET_MAX_LEN          576

#define MV_GVCP_HEARTBEAT_TIMEOUT       3000  //Factory Default
#define MV_GVCP_HEARTBEAT_INTERVAL      500   //ms

/*The initial value of req_id is not specified, but it cannot be 0.*/
#define MV_GVCP_REQ_ID_INIT             1

/*540 / 4 = 135*/
#define MV_GVCP_READ_REG_MAX_NUM        135
/*540 / 8 = 67.5 ~= 67*/
#define MV_GVCP_WRITE_REG_MAX_NUM       67

/*540 - 4 = 536*/
#define MV_GVCP_READ_MEM_MAX_LEN        536
#define MV_GVCP_WRITE_MEM_MAX_LEN       536

#define MV_GVCP_URL_MAX_LEN             512

#define MV_GVCP_SC_X_ADDRESS_UNIT       0x40

/*IP HEADER(20)+UDP HEADER(8)+GVSP HEADER(8)+PAYLOAD DATA LEN(1000)*/
#define MV_GVCP_GVSP_MAX_PACKET_SIZE    1036    //1280//1048

#define MV_GVCP_MAX_SCPSx_VALUE         (1024 * 10)
#define MV_GVCP_MIN_SCPSx_VALUE         (64)
#define MV_GVCP_DEFAULT_SCPSx_VALUE     (1500)



#define MV_GVSP_MAX_PAYLOAD_SIZE        (MV_GVCP_GVSP_MAX_PACKET_SIZE - 36)
#define MV_GVCP_GVSP_MAX_DELAY_SEC      3

#define MV_GVCP_CCP_EXCLUSIVE_ACCESS    0x1
#define MV_GVCP_CCP_CONTROL_ACCESS      0x2
#define MV_GVCP_CCP_CONTROL_SWITCH      0x6

/************************************************************************
 * GVCP_HEADER for two kinds as CMD_MSG_HEADER amd ACK_MSG_HEADER
 ************************************************************************/
// Command message header
typedef struct _CMD_MSG_HEADER_
{
	unsigned char       cKeyValue;      // [8bits] 0x42, GVCP defined key value

	/*
	 * The upper 4bits are specific ro each GVCP commands. The lower 4bits are common to all GVCP commands.
	 * The bit7 indicates if requires the recipient of this message to send an acknowledge message or not.
	 * Must be set 0 for every unused bit.
	 *    0   1   2   3   4   5   6   7
	 * +---+---+---+---+---+---+---+---+
	 * |    special    |    common     |
	 * +---+---+---+---+---+---+---+---+
	 */
	unsigned char       cFlg;			// [8bits]
	unsigned short      nCommand;	// [16bits] Command message value.
	unsigned short      nLength;		// [16bits] Number of valid data bytes in this message, not including this header.
	unsigned short      nReqId;		// [16bits] This field is the request ID generated by the application. Must never be set to 0
} CMD_MSG_HEADER;

// Acknowledge message header
typedef struct _ACK_MSG_HEADER_
{
	unsigned short      nStatus;		// [16bits] Status of the requested operation
	unsigned short      nAckMsgValue;	// [16bits] Acknowledge message value
	unsigned short      nLength;		// [16bits] Number of valid data bytes in this message, not including this header
	unsigned short      nAckId;		// [16bits] This field is the acknowledge ID and the same value as the corresponding command req_id
} ACK_MSG_HEADER;

/************************************************************************
 *  GVCP_PAYLOAD define.
 ************************************************************************/

/***************************************************
 *  1. [CMD] Discovery command. No need to define.
 *	flag field :
 *		bit 0~2, reserved, set to 0 on transmission, ignore on reception
 *		bit 3, allows broadcast of acknowledge.
 *		bit 4~7, use standard definition from GVCP header;
  *	(must supported)
 ***************************************************/

/***************************************************
 *  2. [ACK] Discovery acknowledge message. Define as DISCOVERY_ACK_MSG
 *	(Must supported)
 ***************************************************/
typedef struct _DISCOVERY_ACK_MSG_
{
	unsigned short nMajorVer;
	unsigned short nMinorVer;
	unsigned int   nDeviceMode;
	unsigned short nRes1;
	unsigned short nMacAddrHigh;
	unsigned int   nMacAddrLow;
	unsigned int   nIpCfgOption;
	unsigned int   nIpCfgCurrent;       //IP configuration:bit31-static bit30-dhcp bit29-lla
	unsigned int   nRes2[3];
	unsigned int   nCurrentIp;
	unsigned int   nRes3[3];
	unsigned int   nCurrentSubNetMask;
	unsigned int   nRes4[3];
	unsigned int   nDefultGateWay;
	unsigned char  chManufacturerName[32];
	unsigned char  chModelName[32];
	unsigned char  chDeviceVersion[32];
	unsigned char  chManufacturerSpecificInfo[48];
	unsigned char  chSerialNumber[16];
	unsigned char  chUserDefinedName[16];
} DISCOVERY_ACK_MSG;

/***************************************************
 *  3. [CMD] Force IP. Define as FORCEIP_CMD_MSG
 *	flag field :
 *		bit 0~2, reserved, set to 0 on transmission, ignore on reception
 *		bit 3, allows broadcast of acknowledge.
 *		bit 4~7, use standard definition from GVCP header;
 *	(must supported)
 ***************************************************/
typedef struct _FORCEIP_CMD_MSG_
{
	unsigned char       nReserved0[2];
	unsigned short      nMacAddrHigh;
	unsigned int        nMacAddrLow;
	unsigned int        nReserved1[3];
	unsigned int        nStaticIp;      // If this field is 0, then the device MUST restart its IP configuration cycle on all its network interface without sending a FORCEIP_ACK back to the application
	unsigned int        nReserved2[3];
	unsigned int        nStaticSubNetMask;
	unsigned int        nReserved3[3];
	unsigned int        nStaticDefaultGateWay;
} FORCEIP_CMD_MSG;

/***************************************************
 *  4. [ACK] Force IP. No need to define. but need to use new IP to send packet.
 *	(must supported)
 ***************************************************/

/***************************************************
 *  5. [CMD] Read register, Define as a serial of value with 32bits (At least one)
 *	flag field :
 *		bit 0~2, reserved, set to 0 on transmission, ignore on reception
 *		bit 3, allows broadcast of acknowledge.
 *		bit 4~7, use standard definition from GVCP header;
 *	(must supported)
 ***************************************************/

/**************************************************
 *  6. [ACK] Read register, Define as a serial of value with 32bits
 *	(must supported)
 ***************************************************/

/***************************************************
 *  7. [CMD] Write register. Define as WRITEREG_CMD_MSG (At least one, at most 67)
 *	flag field :
 *		bit 0~2, reserved, set to 0 on transmission, ignore on reception
 *		bit 3, allows broadcast of acknowledge.
 *	(must supported)
 ***************************************************/
typedef struct _WRITEREG_CMD_MSG_
{
	unsigned int        nRegAddress;   // Address of the data being written. It must be aligned on a 32-bit boundary
	unsigned int        nRegData;		// Value of the data to write
} WRITEREG_CMD_MSG;

/***************************************************
 *  8. [ACK] Write register. Define as WRITEREG_ACK_MSG
 *	write operations before the error are correctly completed by the device. All subsequent write operations after the index in this request are discarded.
 *	(must supported)
 ***************************************************/
#define MV_MAX_WRITEREG_INDEX      67
typedef struct _WRITEREG_ACK_MSG_
{
	unsigned short      nReserved;// Set to 0 on transmission, ignore on reception
	unsigned short      nIndex;      // On success, this field indicates the number of write operation successfully completed
							// On failure, this field indicates the index of the register in the list (from 0 to 66) where the error occurred.
} WRITEREG_ACK_MSG;

/***************************************************
 *  9. [CMD] Read memory, define as READMEM_CMD_MSG
 *		bit 0~2, reserved, set to 0 on transmission, ignore on reception
 *		bit 3, allows broadcast of acknowledge.
 *		bit 4~7, use standard definition from GVCP header;
 *	(must supported)
 ***************************************************/
typedef struct _READMEM_CMD_MSG_
{
	unsigned int        nMemAddress;	// Address to read from. Address is automatically incremented for successive data
	unsigned short      nReserved;	// Set to 0 on transmission, ignore on reception
	unsigned short      nMemLen;		// Number of bytes to read from device memory. It must be a multiple of 4 bytes
} READMEM_CMD_MSG;

/***************************************************
 * 10. [ACK] Read memory, define as READMEM_ACK_MSG
 *	(must supported)
 ***************************************************/
typedef struct _READMEM_ACK_MSG_
{
	unsigned int        nMemAddress;    // Address where the data was read from
	unsigned char       chReadMemData[MV_GVCP_MAX_PAYLOAD_LEN]; // 8-bit data retrieved from the device registers. Data is copied byte by byte from device memory into this register
} READMEM_ACK_MSG;

/***************************************************
 * 11. [CMD] Write memory, WRITEMEM_CMD_MSG
 *	flag:	bit 0~2, reserved, set to 0
 *		bit 3, allowing response using multicast.
 *    (must supported)
 ***************************************************/
typedef struct _WRITEMEM_CMD_MSG_
{
	unsigned int        nMemAddress;    // Address of the first data being written. Address is automatically incremented for successive data
	unsigned char       chWriteMemData[MV_GVCP_MAX_PAYLOAD_LEN]; // Value of the 8-bit data to write. The number of data to write must be a multiple of 4 bytes
} WRITEMEM_CMD_MSG;

/***************************************************
 * 12. [ACK] Write memory, WRITEMEM_ACK_MSG
 *    (must supported)
 ***************************************************/
typedef struct _WRITEMEM_ACK_MSG_
{
	unsigned short      nReserved;	// set to 0 on transmission, ignore on reception
	unsigned short      nIndex;		// On success, this field indicates the number of write operations (in bytes) successfully completed
								// On failure, this field indicates the index of the data in the list (from 0 to 535) where the error occurred
} WRITEMEM_ACK_MSG;


/***************************************************
 * 13. [CMD] Packet resend, PACKETRESEND_CMD_MSG
 *	flag:	bit 0~2, reserved, set to 0
 *		bit 3,-- set 1, the type of block_id is 64bits and packet_id is 32bits
 *			-- set 0, the type of block_id is 16bits and packet_id is 24bits
 *	[Conditional Requirement] support when the bit 29 of MV_REG_GVCPCapability(0x0934) is set to 1
 ***************************************************/
typedef struct _PACKETRESEND_CMD_MSG_
{
	unsigned short      nStreamChannelIdx;   // The Index of stream channel

	/*
	 * If the bit3 of "flag" is set to 0, this field represents block_id.
	 * If the bit3 of "flag" is set to 1, indicates this field is reserved. Set to 0.
	 */
	unsigned short      nBlockId;

	/*
	 * If the bit3 of "flag" is set to 0, packet id only uses the lowest 24 bits. Set to 0 in highest 8 bits.
	 * If the bit3 of "flag" is set to 1, all 32bits will be used.
	 */
	unsigned int        nFirstPacketId;

	/*
	 * last id must greater or equal than first id
	 * If the bit3 of "flag" is set to 0, packet id only uses the lowest 24 bits. set to 0 in highest 8 bits. If last id is 0xFFFFFF, resend all packets.
	 * If the bit3 of "flag" is set to 1, all 32bits will be used. If last id is 0xFFFFFFFF, resend all packets.
	 */
	unsigned int        nLastPacketId;

	// Only available when the bit3 of "flag" is set to 1
	unsigned int        nBlockIdHigh;
	unsigned int        nBlockIdLow;
} PACKETRESEND_CMD_MSG;

/***************************************************
 * 14. [ACK] Packet resend. No define.
 ***************************************************/

/***************************************************
 * 15. [ACK] Pending, define as PENDING_ACK_MSG
 *	[Conditional Requirement] MV_REG_PendingTimeout(0x0958)
 ***************************************************/
typedef struct _PENDING_ACK_MSG_
{
	unsigned short      reserved;               // set to 0 on transmission, ignore on reception
	unsigned short      time_to_completion;     // Number of ms to complete the pending request. The application ACK timeout should be set to a value larger or equal to this value
} PENDING_ACK_MSG;

/***************************************************
 * 16. [CMD] Action, define as ACTION_CMD_MSG
 *	flag:	bit 1~3, reserved, set to 0
 *		bit 0,-- set 1, include action_time field
 *			-- set 0, NOT include action_time field.
 *	[Conditional Requirement] support when the bit 25 of MV_REG_GVCPCapability(0x0934) is set to 1
 ***************************************************/
typedef struct _ACTION_CMD_MSG_
{
	unsigned int        nDeviceKey;
	unsigned int        nGroupKey;
	unsigned int        nGroupMask;

	// Including below field only when the bit 0 of flag has been set to 1
	unsigned int        nActionTimeHigh;
	unsigned int        nActionTimeLow;
} ACTION_CMD_MSG;

/**************************************************
 * 17. [CMD] Event, define as EVENT_CMD_MSG
 *	flag:	bit 0~2, reserved, set to 0
 *		bit 3,-- set 1, the type of block_id is 64bits and packet_id is 32bits
 *			-- set 0, the type of block_id is 16bits and packet_id is 24bits
 *	[Conditional Requirement] support when the bit 31 of MV_REG_GVCPCapability(0x0934) is set to 1.
 ***************************************************/
typedef struct _EVENT_CMD_MSG_
{
	unsigned short      event_size;
	unsigned short      event_identifier;
	unsigned short      stream_channel_index;

	/*
	 * If the bit3 of "flag" is set to 0, this field represents block_id.
	 * If the bit3 of "flag" is set to 1, indicates this field is reserved. Set to 0.
	 */
	unsigned short      block_id;

	// Including below 2 fields only when the bit 3 of flag has been set to 1
	unsigned int        block_id_high;
	unsigned int        block_id_low;

	unsigned int        timestamp_high;
	unsigned int        timestamp_low;
} EVENT_CMD_MSG;

/***************************************************
 * 18. [CMD] Event data, define as EVENTDATA_CMD_MSG
 *	flag:	bit 0~2, reserved, set to 0
 *		bit 3,-- set 1, the type of block_id is 64bits and packet_id is 32bits
 *			-- set 0, the type of block_id is 16bits and packet_id is 24bits
 *	[Conditional Requirement]
 ***************************************************/
typedef struct _EVENTDATA_CMD_MSG_
{
	unsigned short      event_size;
	unsigned short      nEventId;
	unsigned short      nStreamChannelIdx;

	/*
	 * If the bit3 of "flag" is set to 0, this field represents block_id.
	 * If the bit3 of "flag" is set to 1, indicates this field is reserved. Set to 0.
	 */
	unsigned short      nBlockId;

	// Including below 2 fields only when the bit 3 of flag has been set to 1
	unsigned int        nBlockIdHigh;
	unsigned int        nBlockIdLow;

	unsigned int        nTimeStampHigh;
	unsigned int        nTimeStampLow;
} EVENTDATA_CMD_MSG;

#define ExclusivePrivilege					1
#define ExclusivePrivilegeWithSwitchoverKey			2
#define ControlPrivilege					3
#define ControlPrivilegeWithSwitchoverKey			4
#define ControlSwitchoverEnablePrivilege			5
#define ControlSwitchoverEnablePrivilegeWithSwitchoverKey	6
#define MonitorPrivilege					7

#endif  // __MV_GVCP_DEFINE_H__
