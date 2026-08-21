#ifndef __SECRET_SKIN_SHA_H__
#define __SECRET_SKIN_SHA_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

void SecretSkin_load_sha_md();
void SecretSkin_free_sha_md();

extern EVP_MD   *SecretSkin_sha_md;
extern EVP_MD   *SecretSkin_sha224_md;
extern EVP_MD   *SecretSkin_sha256_md;
extern EVP_MD   *SecretSkin_sha384_md;
extern EVP_MD   *SecretSkin_sha512_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_SHA_H__
