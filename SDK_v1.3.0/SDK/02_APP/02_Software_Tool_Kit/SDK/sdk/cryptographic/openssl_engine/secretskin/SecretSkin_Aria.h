#ifndef __SECRET_SKIN_ARIA_H__
#define __SECRET_SKIN_ARIA_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SS_ARIA_BLOCK_SIZE      16

void SecretSkin_load_aria_cipher();
void SecretSkin_free_aria_cipher();
void Loading_SecretSkin_aria_128_ecb();
void Loading_SecretSkin_aria_128_cbc();
void Loading_SecretSkin_aria_128_ctr();
void Loading_SecretSkin_aria_128_ccm();
void Loading_SecretSkin_aria_128_gcm();
void Loading_SecretSkin_aria_192_ecb();
void Loading_SecretSkin_aria_192_cbc();
void Loading_SecretSkin_aria_192_ctr();
void Loading_SecretSkin_aria_192_ccm();
void Loading_SecretSkin_aria_192_gcm();
void Loading_SecretSkin_aria_256_ecb();
void Loading_SecretSkin_aria_256_cbc();
void Loading_SecretSkin_aria_256_ctr();
void Loading_SecretSkin_aria_256_ccm();
void Loading_SecretSkin_aria_256_gcm();

extern EVP_CIPHER *SecretSkin_aria_128_ecb;
extern EVP_CIPHER *SecretSkin_aria_128_cbc;
extern EVP_CIPHER *SecretSkin_aria_128_ctr;
extern EVP_CIPHER *SecretSkin_aria_128_ccm;
extern EVP_CIPHER *SecretSkin_aria_128_gcm;

extern EVP_CIPHER *SecretSkin_aria_192_ecb;
extern EVP_CIPHER *SecretSkin_aria_192_cbc;
extern EVP_CIPHER *SecretSkin_aria_192_ctr;
extern EVP_CIPHER *SecretSkin_aria_192_ccm;
extern EVP_CIPHER *SecretSkin_aria_192_gcm;

extern EVP_CIPHER *SecretSkin_aria_256_ecb;
extern EVP_CIPHER *SecretSkin_aria_256_cbc;
extern EVP_CIPHER *SecretSkin_aria_256_ctr;
extern EVP_CIPHER *SecretSkin_aria_256_ccm;
extern EVP_CIPHER *SecretSkin_aria_256_gcm;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_ARIA_H__
