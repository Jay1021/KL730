#ifndef __SECRET_SKIN_AES_H__
#define __SECRET_SKIN_AES_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SS_AES_BLOCK_SIZE       16
#define USE_HARDWARE_GCM        1
#define USE_HARDWARE_CCM        1
//#define GCM_CCM_TIME_CALCULATION_ENABLE

void SecretSkin_load_aes_cipher();
void SecretSkin_free_aes_cipher();
void Loading_SecretSkin_aes_128_ecb();
void Loading_SecretSkin_aes_128_cbc();
void Loading_SecretSkin_aes_128_ctr();
void Loading_SecretSkin_aes_128_ccm();
void Loading_SecretSkin_aes_128_gcm();
void Loading_SecretSkin_aes_128_xts();
void Loading_SecretSkin_aes_128_wrap();
void Loading_SecretSkin_aes_192_ecb();
void Loading_SecretSkin_aes_192_cbc();
void Loading_SecretSkin_aes_192_ctr();
void Loading_SecretSkin_aes_192_ccm();
void Loading_SecretSkin_aes_192_gcm();
void Loading_SecretSkin_aes_192_wrap();
void Loading_SecretSkin_aes_256_ecb();
void Loading_SecretSkin_aes_256_cbc();
void Loading_SecretSkin_aes_256_ctr();
void Loading_SecretSkin_aes_256_ccm();
void Loading_SecretSkin_aes_256_gcm();
void Loading_SecretSkin_aes_256_xts();
void Loading_SecretSkin_aes_256_wrap();

extern EVP_CIPHER *SecretSkin_aes_128_ecb;
extern EVP_CIPHER *SecretSkin_aes_128_cbc;
extern EVP_CIPHER *SecretSkin_aes_128_ctr;
extern EVP_CIPHER *SecretSkin_aes_128_ccm;
extern EVP_CIPHER *SecretSkin_aes_128_gcm;
extern EVP_CIPHER *SecretSkin_aes_128_xts;
extern EVP_CIPHER *SecretSkin_aes_128_wrap;

extern EVP_CIPHER *SecretSkin_aes_192_ecb;
extern EVP_CIPHER *SecretSkin_aes_192_cbc;
extern EVP_CIPHER *SecretSkin_aes_192_ctr;
extern EVP_CIPHER *SecretSkin_aes_192_ccm;
extern EVP_CIPHER *SecretSkin_aes_192_gcm;
extern EVP_CIPHER *SecretSkin_aes_192_wrap;

extern EVP_CIPHER *SecretSkin_aes_256_ecb;
extern EVP_CIPHER *SecretSkin_aes_256_cbc;
extern EVP_CIPHER *SecretSkin_aes_256_ctr;
extern EVP_CIPHER *SecretSkin_aes_256_ccm;
extern EVP_CIPHER *SecretSkin_aes_256_gcm;
extern EVP_CIPHER *SecretSkin_aes_256_xts;
extern EVP_CIPHER *SecretSkin_aes_256_wrap;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_AES_H__
