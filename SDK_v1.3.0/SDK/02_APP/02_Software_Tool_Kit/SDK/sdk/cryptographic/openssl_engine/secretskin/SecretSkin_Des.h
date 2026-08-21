#ifndef __SECRET_SKIN_DES_H__
#define __SECRET_SKIN_DES_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

void SecretSkin_load_des_cipher();
void SecretSkin_free_des_cipher();
void Loading_SecretSkin_des_cbc();
void Loading_SecretSkin_des_ecb();
void Loading_SecretSkin_des_ede3_ecb();
void Loading_SecretSkin_des_ede3_cbc();

extern EVP_CIPHER   *SecretSkin_des_ecb;
extern EVP_CIPHER   *SecretSkin_des_cbc;
extern EVP_CIPHER   *SecretSkin_des_ede3_ecb;
extern EVP_CIPHER   *SecretSkin_des_ede3_cbc;


#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_DES_H__
