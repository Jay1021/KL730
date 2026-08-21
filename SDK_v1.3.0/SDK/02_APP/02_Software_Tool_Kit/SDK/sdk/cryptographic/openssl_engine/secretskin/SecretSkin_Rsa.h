#ifndef __SECRET_SKIN_RSA_H__
#define __SECRET_SKIN_RSA_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
int SecretSkin_rsa_pub_enc(int flen, const unsigned char *from, unsigned char *to, RSA *rsa, int padding);
int SecretSkin_rsa_pub_dec(int flen, const unsigned char *from, unsigned char *to, RSA *rsa, int padding);
int SecretSkin_rsa_pri_enc(int flen, const unsigned char *from, unsigned char *to, RSA *rsa, int padding);
int SecretSkin_rsa_pri_dec(int flen, const unsigned char *from, unsigned char *to, RSA *rsa, int padding);
int SecretSkin_rsa_mod_exp(BIGNUM *r0, const BIGNUM *I, RSA *rsa, BN_CTX *ctx);
*/

int SecretSkin_rsa_init(EVP_PKEY_CTX *ctx);
int SecretSkin_rsa_finish(RSA *rsa);
void SecretSkin_free_rsa_md();
EVP_PKEY_METHOD* SecretSkin_load_rsa_md();
EVP_PKEY_METHOD* Loading_SecretSkin_rsa_md();

extern EVP_PKEY_METHOD *SecretSkin_rsa_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_RSA_H__
