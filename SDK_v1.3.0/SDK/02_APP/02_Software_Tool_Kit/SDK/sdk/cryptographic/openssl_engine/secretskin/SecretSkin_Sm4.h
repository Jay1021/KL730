#ifndef __SECRET_SKIN_SM4_H__
#define __SECRET_SKIN_SM4_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

void SecretSkin_load_sm4_cipher();
void SecretSkin_free_sm4_cipher();
void Loading_SecretSkin_sm4_ecb();
void Loading_SecretSkin_sm4_cbc();
void Loading_SecretSkin_sm4_ctr();

extern EVP_CIPHER *SecretSkin_sm4_ecb;
extern EVP_CIPHER *SecretSkin_sm4_cbc;
extern EVP_CIPHER *SecretSkin_sm4_ctr;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_SM4_H__
