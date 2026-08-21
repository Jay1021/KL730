/* crypto/engine/eng_openssl.c */
/* Written by Geoff Thorpe (geoff@geoffthorpe.net) for the OpenSSL
 * project 2000.
 */
/* ====================================================================
 * Copyright (c) 1999-2001 The OpenSSL Project.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * 3. All advertising materials mentioning features or use of this
 *    software must display the following acknowledgment:
 *    "This product includes software developed by the OpenSSL Project
 *    for use in the OpenSSL Toolkit. (http://www.OpenSSL.org/)"
 *
 * 4. The names "OpenSSL Toolkit" and "OpenSSL Project" must not be used to
 *    endorse or promote products derived from this software without
 *    prior written permission. For written permission, please contact
 *    licensing@OpenSSL.org.
 *
 * 5. Products derived from this software may not be called "OpenSSL"
 *    nor may "OpenSSL" appear in their names without prior written
 *    permission of the OpenSSL Project.
 *
 * 6. Redistributions of any form whatsoever must retain the following
 *    acknowledgment:
 *    "This product includes software developed by the OpenSSL Project
 *    for use in the OpenSSL Toolkit (http://www.OpenSSL.org/)"
 *
 * THIS SOFTWARE IS PROVIDED BY THE OpenSSL PROJECT ``AS IS'' AND ANY
 * EXPRESSED OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE OpenSSL PROJECT OR
 * ITS CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 * ====================================================================
 *
 * This product includes cryptographic software written by Eric Young
 * (eay@cryptsoft.com).  This product includes software written by Tim
 * Hudson (tjh@cryptsoft.com).
 *
 */
/* ====================================================================
 * Copyright 2002 Sun Microsystems, Inc. ALL RIGHTS RESERVED.
 * ECDH support in OpenSSL originally developed by
 * SUN MICROSYSTEMS, INC., and contributed to the OpenSSL project.
 */

/*!
 *******************************************************************************
 * Copyright 2006-2010 VATICS, Inc. All rights reserved.
 *
 * \file
 * eng_SecretSkin.c
 *
 * \brief
 * SecretSkin openssl engine implementation file
 *
 * \date
 * 2008/10/14
 *
 * \author
 * DJhow.Tu
 *
 *
 *******************************************************************************
 */

#include "SecretSkin.h"
#include "SecretSkin_Des.h"
#include "SecretSkin_Aes.h"
//#include "SecretSkin_Aria.h"
#include "SecretSkin_Chacha20.h"
#include "SecretSkin_Sm4.h"
#include "SecretSkin_Sha.h"
#include "SecretSkin_Sm3.h"
#include "SecretSkin_Rand.h"
#include "SecretSkin_dh.h"
//#include "SecretSkin_Rsa.h"
//#include "SecretSkin_Dsa.h"
#include "SecretSkin_Ec.h"
#include "SecretSkin_Sm2.h"
#include <string.h>

#define SS_N_ELEMENTS(arr)                      (sizeof (arr) / sizeof ((arr)[0]))

//static unsigned int SecretSkin_Initial(void);
static unsigned int SecretSkin_Release(void);
static int SecretSkin_destroy(ENGINE *e);
static int SecretSkin_ciphers(ENGINE *e, const EVP_CIPHER **cipher, const int **nids, int nid);
static int SecretSkin_digests(ENGINE *e, const EVP_MD **digest, const int **nids, int nid);
#ifndef OPENSSL_NO_RSA
//static EVP_PKEY_METHOD * SecretSkin_rsa();
#endif
static EVP_PKEY_METHOD * SecretSkin_dh();
#ifndef OPENSSL_NO_DSA
//static DSA_METHOD * SecretSkin_dsa(ENGINE *e);
#endif
#ifndef OPENSSL_NO_EC
static EC_KEY_METHOD * SecretSkin_ec(ENGINE *e);
static EVP_PKEY_METHOD * SecretSkin_eddsa();
static EVP_PKEY_METHOD * SecretSkin_x25519();
#endif
#ifndef OPENSSL_NO_SM2
static EVP_PKEY_METHOD * SecretSkin_sm2();
#endif

/* The constants used when creating the ENGINE */
static const char *engine_SecretSkin_id = "SecretSkin";
static const char *engine_SecretSkin_name = "DCE engine support";


static int pkey_meths(ENGINE *e, EVP_PKEY_METHOD **pmeth,
                           const int **nids, int nid)
{
    (void)e;

    static int pkey_nids[] = {
        //EVP_PKEY_RSA,
        EVP_PKEY_DH,
        EVP_PKEY_ED25519,
        EVP_PKEY_X25519,
        EVP_PKEY_SM2,
        0
    };
    if (!pmeth) {
        *nids = pkey_nids;
        return 1;
    }
    /*
    if (nid == EVP_PKEY_RSA) {
        *pmeth = SecretSkin_rsa();
        return 1;
    } else*/
    if (nid == EVP_PKEY_DH) {
        *pmeth = SecretSkin_dh();
        return 1;
    } else if (nid == EVP_PKEY_ED25519) {
        *pmeth = SecretSkin_eddsa();
        return 1;
    } else if (nid == EVP_PKEY_X25519) {
        *pmeth = SecretSkin_x25519();
        return 1;
    } else if (nid == EVP_PKEY_SM2) {
        *pmeth = SecretSkin_sm2();
        return 1;
    }
    *pmeth = NULL;
    return 0;
}

/* This internal function is used by ENGINE_SecretSkin() and possibly by the
 * "dynamic" ENGINE support too */

static int SecretSkin_bind_helper(ENGINE *e)
{
    if(!ENGINE_set_id(e, engine_SecretSkin_id)
       || !ENGINE_set_destroy_function(e, SecretSkin_destroy)
       || !ENGINE_set_name(e, engine_SecretSkin_name)
#ifndef OPENSSL_NO_DSA
//       || !ENGINE_set_DSA(e, SecretSkin_dsa(e))
#endif
#ifndef OPENSSL_NO_EC
       || !ENGINE_set_EC(e, SecretSkin_ec(e))
#endif
    || !ENGINE_set_pkey_meths(e, pkey_meths)
       || !ENGINE_set_ciphers(e, SecretSkin_ciphers)
       || !ENGINE_set_digests(e, SecretSkin_digests)
       //|| !ENGINE_set_RAND(e, &SecretSkin_rand_md)
       //|| !ENGINE_set_RSA(e, SecretSkin_rsa(e))
       /*   || !ENGINE_set_ctrl_function(e, SecretSkin_ctrl)
        || !ENGINE_set_cmd_defns(e, SecretSkin_defns)*/) {
        return 0;
        /* If we add errors to this ENGINE, ensure the error handling is setup here */
        /* openssl_load_error_strings(); */
    }
    return 1;
}

static ENGINE *engine_SecretSkin(void)
{
    ENGINE *ret = ENGINE_new();
    printf("[SecretSkin] You just add engine_SecretSkin!!\n");
    if (!ret) {
        return NULL;
    }
    if (!SecretSkin_bind_helper(ret)) {
        ENGINE_free(ret);
        return NULL;
    }
    return ret;
}

static int SecretSkin_destroy(ENGINE *e)
{
    (void)e;
    SecretSkin_Release();
    return 1;
}


void ENGINE_load_SecretSkin(void)
{
    ENGINE *toadd = engine_SecretSkin();
    if(!toadd) {
        return;
    }
    ENGINE_add(toadd);
    /* If the "add" worked, it gets a structural reference. So either way,
     * we release our just-created reference. */
    ENGINE_free(toadd);
    ERR_clear_error();
}

/* This stuff is needed if this ENGINE is being compiled into a self-contained
 * shared-library. */
#ifdef ENGINE_DYNAMIC_SUPPORT
static int SecretSkin_bind_fn(ENGINE *e, const char *id)
{
    if(id && (strcmp(id, engine_SecretSkin_id) != 0)) {
        return 0;
    }
    if(!SecretSkin_bind_helper(e)) {
        return 0;
    }
    return 1;
}
IMPLEMENT_DYNAMIC_CHECK_FN()
IMPLEMENT_DYNAMIC_BIND_FN(SecretSkin_bind_fn)
#endif /* ENGINE_DYNAMIC_SUPPORT */

static int SecretSkin_cipher_nids[] = {
    NID_des_ecb,
    NID_des_cbc,
    NID_des_ede3_ecb,
    NID_des_ede3_cbc,

    NID_aes_128_ecb,
    NID_aes_128_cbc,
    NID_aes_128_ctr,
    NID_aes_128_ccm,
    NID_aes_128_gcm,
    NID_aes_128_xts,
    NID_id_aes128_wrap,

    NID_aes_192_ecb,
    NID_aes_192_cbc,
    NID_aes_192_ctr,
    NID_aes_192_ccm,
    NID_aes_192_gcm,
    NID_id_aes192_wrap,

    NID_aes_256_ecb,
    NID_aes_256_cbc,
    NID_aes_256_ctr,
    NID_aes_256_ccm,
    NID_aes_256_gcm,
    NID_aes_256_xts,
    NID_id_aes256_wrap,

    NID_aria_128_ecb,
    NID_aria_128_cbc,
    NID_aria_128_ctr,
    NID_aria_128_ccm,
    NID_aria_128_gcm,

    NID_aria_192_ecb,
    NID_aria_192_cbc,
    NID_aria_192_ctr,
    NID_aria_192_ccm,
    NID_aria_192_gcm,

    NID_aria_256_ecb,
    NID_aria_256_cbc,
    NID_aria_256_ctr,
    NID_aria_256_ccm,
    NID_aria_256_gcm,

    NID_chacha20,
    NID_chacha20_poly1305,

    NID_sm4_ecb,
    NID_sm4_cbc,
    NID_sm4_ctr,
};
/*
static EVP_PKEY_METHOD * SecretSkin_rsa()
{
    return (EVP_PKEY_METHOD *)SecretSkin_load_rsa_md();
}
*/
static EVP_PKEY_METHOD * SecretSkin_dh()
{
    return (EVP_PKEY_METHOD *)SecretSkin_load_dh_md();
}

#ifndef OPENSSL_NO_DSA
/*
static DSA_METHOD * SecretSkin_dsa(ENGINE *e)
{
    (void)e;
    return (DSA_METHOD *)SecretSkin_load_dsa_md();
}
*/
#endif
#ifndef OPENSSL_NO_EC
static EC_KEY_METHOD * SecretSkin_ec(ENGINE *e)
{
    (void)e;
    return (EC_KEY_METHOD *)SecretSkin_load_ec_key_md();
}
static EVP_PKEY_METHOD * SecretSkin_eddsa()
{
    return (EVP_PKEY_METHOD *)SecretSkin_load_eddsa_md();
}
static EVP_PKEY_METHOD * SecretSkin_x25519()
{
    return (EVP_PKEY_METHOD *)SecretSkin_load_x25519_md();
}
#endif
#ifndef OPENSSL_NO_SM2
static EVP_PKEY_METHOD * SecretSkin_sm2()
{
    return (EVP_PKEY_METHOD *)SecretSkin_load_sm2_md();
}
#endif

static int SecretSkin_cipher_nids_number = SS_N_ELEMENTS(SecretSkin_cipher_nids);

static int SecretSkin_ciphers(ENGINE *e, const EVP_CIPHER **cipher, const int **nids, int nid)
{
    (void)e;
    if(!cipher) {
        /* We are returning a list of supported nids */
        *nids = SecretSkin_cipher_nids;
        return SecretSkin_cipher_nids_number;
    }

    SecretSkin_load_des_cipher();
    SecretSkin_load_aes_cipher();
//    SecretSkin_load_aria_cipher();
    SecretSkin_load_chacha_cipher();
    SecretSkin_load_sm4_cipher();
    /* We are being asked for a specific cipher */
    switch (nid) {
    case NID_des_ecb:
        *cipher = SecretSkin_des_ecb;
        break;
    case NID_des_cbc:
        *cipher = SecretSkin_des_cbc;
        break;
    case NID_des_ede3_ecb:
        *cipher = SecretSkin_des_ede3_ecb;
        break;
    case NID_des_ede3_cbc:
        *cipher = SecretSkin_des_ede3_cbc;
        break;
    case NID_aes_128_ecb:
        *cipher = SecretSkin_aes_128_ecb;
        break;
    case NID_aes_128_cbc:
        *cipher = SecretSkin_aes_128_cbc;
        break;
    case NID_aes_128_ctr:
        *cipher = SecretSkin_aes_128_ctr;
        break;
    case NID_aes_128_ccm:
        *cipher = SecretSkin_aes_128_ccm;
        break;
    case NID_aes_128_gcm:
        *cipher = SecretSkin_aes_128_gcm;
        break;
    case NID_aes_128_xts:
        *cipher = SecretSkin_aes_128_xts;
        break;
    case NID_id_aes128_wrap:
        *cipher = SecretSkin_aes_128_wrap;
        break;
    case NID_aes_192_ecb:
        *cipher = SecretSkin_aes_192_ecb;
        break;
    case NID_aes_192_cbc:
        *cipher = SecretSkin_aes_192_cbc;
        break;
    case NID_aes_192_ctr:
        *cipher = SecretSkin_aes_192_ctr;
        break;
    case NID_aes_192_ccm:
        *cipher = SecretSkin_aes_192_ccm;
        break;
    case NID_aes_192_gcm:
        *cipher = SecretSkin_aes_192_gcm;
        break;
    case NID_id_aes192_wrap:
        *cipher = SecretSkin_aes_192_wrap;
        break;
    case NID_aes_256_ecb:
        *cipher = SecretSkin_aes_256_ecb;
        break;
    case NID_aes_256_cbc:
        *cipher = SecretSkin_aes_256_cbc;
        break;
    case NID_aes_256_ctr:
        *cipher = SecretSkin_aes_256_ctr;
        break;
    case NID_aes_256_ccm:
        *cipher = SecretSkin_aes_256_ccm;
        break;
    case NID_aes_256_gcm:
        *cipher = SecretSkin_aes_256_gcm;
        break;
    case NID_aes_256_xts:
        *cipher = SecretSkin_aes_256_xts;
        break;
    case NID_id_aes256_wrap:
        *cipher = SecretSkin_aes_256_wrap;
        break;
/*
    case NID_aria_128_ecb:
        *cipher = SecretSkin_aria_128_ecb;
        break;
    case NID_aria_128_cbc:
        *cipher = SecretSkin_aria_128_cbc;
        break;
    case NID_aria_128_ctr:
        *cipher = SecretSkin_aria_128_ctr;
        break;
    case NID_aria_128_ccm:
        *cipher = SecretSkin_aria_128_ccm;
        break;
    case NID_aria_128_gcm:
        *cipher = SecretSkin_aria_128_gcm;
        break;
    case NID_aria_192_ecb:
        *cipher = SecretSkin_aria_192_ecb;
        break;
    case NID_aria_192_cbc:
        *cipher = SecretSkin_aria_192_cbc;
        break;
    case NID_aria_192_ctr:
        *cipher = SecretSkin_aria_192_ctr;
        break;
    case NID_aria_192_ccm:
        *cipher = SecretSkin_aria_192_ccm;
        break;
    case NID_aria_192_gcm:
        *cipher = SecretSkin_aria_192_gcm;
        break;
    case NID_aria_256_ecb:
        *cipher = SecretSkin_aria_256_ecb;
        break;
    case NID_aria_256_cbc:
        *cipher = SecretSkin_aria_256_cbc;
        break;
    case NID_aria_256_ctr:
        *cipher = SecretSkin_aria_256_ctr;
        break;
    case NID_aria_256_ccm:
        *cipher = SecretSkin_aria_256_ccm;
        break;
    case NID_aria_256_gcm:
        *cipher = SecretSkin_aria_256_gcm;
        break;
*/
    case NID_chacha20:
        *cipher = SecretSkin_chacha_20;
        break;
    case NID_chacha20_poly1305:
        *cipher = SecretSkin_chacha_20_poly1305;
        break;
    case NID_sm4_ecb:
        *cipher = SecretSkin_sm4_ecb;
        break;
    case NID_sm4_cbc:
        *cipher = SecretSkin_sm4_cbc;
        break;
    case NID_sm4_ctr:
        *cipher = SecretSkin_sm4_ctr;
        break;
    default:
        *cipher = NULL;
        return 0;
    }
    return 1;
}

static int SecretSkin_digest_nids[] = {
    NID_sha1,
    NID_sha224,
    NID_sha256,
    NID_sha384,
    NID_sha512,
    NID_sha3_224,
    NID_sha3_256,
    NID_sha3_384,
    NID_sha3_512,
    NID_sm3
};
static int SecretSkin_digest_nids_number = SS_N_ELEMENTS(SecretSkin_digest_nids);

static int SecretSkin_digests(ENGINE *e, const EVP_MD **digest, const int **nids, int nid)
{
    (void)e;
    if(!digest) {
        // We are returning a list of supported nids
        *nids = SecretSkin_digest_nids;
        return SecretSkin_digest_nids_number;
    }

    SecretSkin_load_sha_md();
    SecretSkin_load_sm3_md();

    // We are being asked for a specific digest
    if(nid == NID_sha1) {
        *digest = SecretSkin_sha_md;
    } else if (nid == NID_sha224) {
        *digest = SecretSkin_sha224_md;
    } else if (nid == NID_sha256) {
        *digest = SecretSkin_sha256_md;
    } else if (nid == NID_sha384) {
        *digest = SecretSkin_sha384_md;
    } else if (nid == NID_sha512) {
        *digest = SecretSkin_sha512_md;
    } else if (nid == NID_sm3) {
        *digest = SecretSkin_sm3_md;
    } else {
        *digest = NULL;
        return 0;
    }

    return 1;
}


static unsigned int SecretSkin_Release(void)
{
    SecretSkin_free_des_cipher();
    SecretSkin_free_aes_cipher();
//    SecretSkin_free_aria_cipher();
    SecretSkin_free_chacha_cipher();
    SecretSkin_free_sm4_cipher();
    SecretSkin_free_sha_md();
    SecretSkin_free_sm3_md();
    SecretSkin_free_dh_md();
//    SecretSkin_free_rsa_md();
//    SecretSkin_free_dsa_md();
    SecretSkin_free_ec_key_md();
    SecretSkin_free_eddsa_md();
    SecretSkin_free_sm2_md();

    printf("[SecretSkin] SecretSkin engine Released! \n");

    return 0;
}

