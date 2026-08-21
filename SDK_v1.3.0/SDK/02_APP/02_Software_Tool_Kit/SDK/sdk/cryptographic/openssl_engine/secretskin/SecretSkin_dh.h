#ifndef __SECRET_SKIN_DH_H__
#define __SECRET_SKIN_DH_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

EVP_PKEY_METHOD* SecretSkin_load_dh_md();
void SecretSkin_free_dh_md();
EVP_PKEY_METHOD* Loading_SecretSkin_dh_md();

extern EVP_PKEY_METHOD*   SecretSkin_dh_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_DH_H__

