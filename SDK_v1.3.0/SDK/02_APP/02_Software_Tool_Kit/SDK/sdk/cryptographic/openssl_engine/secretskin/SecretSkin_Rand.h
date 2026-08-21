#ifndef __SECRET_SKIN_RAND_H__
#define __SECRET_SKIN_RAND_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

int SecretSkin_rand_bytes(unsigned char *ptRandomNum, int dwSize);
int SecretSkin_rand_status(void);

extern RAND_METHOD SecretSkin_rand_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_RAND_H__
