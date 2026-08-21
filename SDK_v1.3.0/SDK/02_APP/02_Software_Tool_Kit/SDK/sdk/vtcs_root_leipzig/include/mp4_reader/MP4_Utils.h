#ifndef __MP4_UTILS_H__
#define __MP4_UTILS_H__
//-------------------------------------------------------------------------------------------------
#ifndef BYTE_REVERSE2
#define BYTE_REVERSE2(a) \
    ((((unsigned short)(a) & 0xFF00) >> 8) | \
    (((unsigned short)(a) & 0x00FF) <<  8))
#endif
//-------------------------------------------------------------------------------------------------
#ifndef BYTE_REVERSE4
#define BYTE_REVERSE4(a) \
    ((((unsigned int)(a) & 0xFF000000) >> 24) |\
    (((unsigned int)(a) & 0x00FF0000) >>  8) |\
    (((unsigned int)(a) & 0x0000FF00) <<  8) |\
    (((unsigned int)(a) & 0x000000FF) << 24))
#endif
//-------------------------------------------------------------------------------------------------
#ifndef BYTE_REVERSE8
#define BYTE_REVERSE8(a) ((((uint64_t)a << 56) | (((uint64_t)a << 40) & 0x00ff000000000000LL) | \
                    (((uint64_t)a << 24) & 0x0000ff0000000000LL) | (((uint64_t)a << 8) & 0x000000ff00000000LL) | \
                    (((uint64_t)a >> 8) & 0x00000000ff000000LL) | (((uint64_t)a >> 24) & 0x0000000000ff0000LL) | \
                    (((uint64_t)a >> 40) & 0x000000000000ff00LL) | (((uint64_t)a >> 56) & 0x00000000000000ffLL)))
#endif

//-------------------------------------------------------------------------------------------------
#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3) \
    ((unsigned int)(unsigned char)(ch0) | \
    ((unsigned int)(unsigned char)(ch1) << 8) | \
    ((unsigned int)(unsigned char)(ch2) << 16) | \
    ((unsigned int)(unsigned char)(ch3) << 24))
#endif
//-------------------------------------------------------------------------------------------------
#endif


