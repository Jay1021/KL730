#ifndef __SECRET_SKIN_CHACHA_20_H__
#define __SECRET_SKIN_CHACHA_20_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SS_CHACHA20_BLOCK_SIZE      64

#define CHACHA20_POLY1305_MAX_IVLEN     12
#define CHACHA20_POLY1305_TAG_LENGTH     16
#define CHACHA_U8TOU32(p)  ( \
                ((unsigned int)(p)[0])     | ((unsigned int)(p)[1]<<8) | \
                ((unsigned int)(p)[2]<<16) | ((unsigned int)(p)[3]<<24)  )


void SecretSkin_load_chacha_cipher();
void SecretSkin_free_chacha_cipher();
void Loading_SecretSkin_chacha_20();
void Loading_SecretSkin_chacha_20_poly1305();

extern EVP_CIPHER *SecretSkin_chacha_20;
extern EVP_CIPHER *SecretSkin_chacha_20_poly1305;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_CHACHA_20_H__
