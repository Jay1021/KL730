#ifndef __SECRET_SKIN_DSA_H__
#define __SECRET_SKIN_DSA_H__
#include "SecretSkin.h"

#ifdef __cplusplus
extern "C" {
#endif

DSA_METHOD* SecretSkin_load_dsa_md();
void SecretSkin_free_dsa_md();
DSA_METHOD* Loading_SecretSkin_dsa_md();

extern DSA_METHOD*  SecretSkin_dsa_md;

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_DSA_H__
