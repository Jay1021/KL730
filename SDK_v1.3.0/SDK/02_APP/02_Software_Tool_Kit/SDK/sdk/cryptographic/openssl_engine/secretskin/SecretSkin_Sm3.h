#ifndef __SECRET_SKIN_SM3_H__
#define __SECRET_SKIN_SM3_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif


#define SS_SM3_DIGEST_LENGTH 32
#define SS_SM3_BLOCK_SIZE   64

void SecretSkin_load_sm3_md();
void SecretSkin_free_sm3_md();

extern EVP_MD   *SecretSkin_sm3_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_SM3_H__
