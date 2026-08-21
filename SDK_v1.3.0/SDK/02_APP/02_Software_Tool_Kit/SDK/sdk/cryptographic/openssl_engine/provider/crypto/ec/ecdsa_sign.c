/*
 * Copyright 2015-2020 The OpenSSL Project Authors. All Rights Reserved.
 *
 * Licensed under the Apache License 2.0 (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://www.openssl.org/source/license.html
 */

/*
 * ECDSA low level APIs are deprecated for public use, but still ok for
 * internal use.
 */
#include "internal/deprecated.h"

#include <openssl/ec.h>
#include "ec_local.h"
#include <openssl/err.h>

ECDSA_SIG *ECDSA_do_sign(const unsigned char *dgst, int dlen, EC_KEY *eckey)
{
    return ECDSA_do_sign_ex(dgst, dlen, NULL, NULL, eckey);
}

ECDSA_SIG *ECDSA_do_sign_ex(const unsigned char *dgst, int dlen,
                            const BIGNUM *kinv, const BIGNUM *rp,
                            EC_KEY *eckey)
{
    if (eckey->meth->sign_sig != NULL)
        return eckey->meth->sign_sig(dgst, dlen, kinv, rp, eckey);
    ERR_raise(ERR_LIB_EC, EC_R_OPERATION_NOT_SUPPORTED);
    return NULL;
}

int ECDSA_sign(int type, const unsigned char *dgst, int dlen, unsigned char
               *sig, unsigned int *siglen, EC_KEY *eckey)
{
    //return ECDSA_sign_ex(type, dgst, dlen, sig, siglen, NULL, NULL, eckey);
    return ECDSA_sign_ex_v(type, dgst, dlen, sig, siglen, NULL, NULL, eckey);
}

int ECDSA_sign_ex(int type, const unsigned char *dgst, int dlen,
                  unsigned char *sig, unsigned int *siglen, const BIGNUM *kinv,
                  const BIGNUM *r, EC_KEY *eckey)
{
    if (eckey->meth->sign != NULL)
        return eckey->meth->sign(type, dgst, dlen, sig, siglen, kinv, r, eckey);

    return 0;
}

int ECDSA_sign_ex_v(int type, const unsigned char *dgst, int dlen,
                  unsigned char *sig, unsigned int *siglen, const BIGNUM *kinv,
                  const BIGNUM *r, EC_KEY *eckey)
{
    const BIGNUM *pPrivateBN = NULL;
    VMF_EC_HANDLE_T* ptECHandle = NULL;
    VMF_EC_STATE_T  tECState;
    const EC_GROUP *group = NULL;
    ECDSA_SIG *ptECSign= ECDSA_SIG_new();
    const BIGNUM *pr = NULL, *ps = NULL;
    int ok = 0;

    memset(&tECState, 0, sizeof(VMF_EC_STATE_T));

    do {
        if( unlikely( (eckey == NULL) || (dgst == NULL) || (dlen <= 0) ) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        ptECHandle = (VMF_EC_HANDLE_T*)EC_KEY_get_ex_data(eckey, 0);
        if(!ptECHandle){
            VMF_EC_INITOPT_T InitOpt;
            BIGNUM *p = NULL;
            BIGNUM *a = NULL;
            BIGNUM *b = NULL;
            BIGNUM *x = NULL;
            BIGNUM *y = NULL;
            BIGNUM *order = NULL;
            BIGNUM *cofactor = NULL;
            BN_CTX *ctx = NULL;
            const EC_POINT *generator = NULL;
            int param_len;

            group = EC_KEY_get0_group(eckey);

            memset(&InitOpt, 0, sizeof(InitOpt));

            do {
                if ((ctx = BN_CTX_new()) == NULL) {
                    printf("[%s:%u] BN_CTX_new == NULL.\n", __func__, __LINE__);
                    break;
                }

                //TODO: NOT sure param_len or len is equal to the length of CurveBits.
                //TODO: Must check.
                param_len = BN_num_bits(EC_GROUP_get0_order(group));
                BN_CTX_start(ctx);
                p = BN_CTX_get(ctx);
                a = BN_CTX_get(ctx);
                b = BN_CTX_get(ctx);
                x = BN_CTX_get(ctx);
                y = BN_CTX_get(ctx);
                order = BN_CTX_get(ctx);
                cofactor = BN_CTX_get(ctx);

            if ( unlikely( !(p && a && b && x && y && order && cofactor) ) ) {
                printf("[%s:%u] BN_CTX_get failed on params: p(%p), a(%p), b(%p), x(%p), y(%p), order(%p).\n", __func__, __LINE__, p, a, b, x, y, order);
                break;
            }

            if (!EC_GROUP_get_curve(group, p, a, b, ctx)) {
                printf("[%s:%u] EC_GROUP_get_curve fail.\n", __func__, __LINE__);
                break;
            }
            if ((generator = EC_GROUP_get0_generator(group)) == NULL) {
                printf("[%s:%u] EC_GROUP_get0_generator fail.\n", __func__, __LINE__);
                break;
            }
            if (!EC_POINT_get_affine_coordinates(group, generator, x, y, ctx)) {
                printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
                break;
            }
            if (!EC_GROUP_get_order(group, order, ctx)) {
                printf("[%s:%u] EC_GROUP_get_order fail.\n", __func__, __LINE__);
                break;
            }

            if (!EC_GROUP_get_cofactor(group, cofactor, ctx)) {
                printf("[%s:%u] EC_GROUP_get_cofactor fail.\n", __func__, __LINE__);
                break;
            }

            InitOpt.tEcCurveRec.pbyP = (unsigned char*)calloc(1, BN_num_bytes(p));
            InitOpt.tEcCurveRec.pbyA = (unsigned char*)calloc(1, BN_num_bytes(a));
            InitOpt.tEcCurveRec.pbyB = (unsigned char*)calloc(1, BN_num_bytes(b));
            InitOpt.tEcCurveRec.pbyECPointX = (unsigned char*)calloc(1, BN_num_bytes(x));
            InitOpt.tEcCurveRec.pbyECPointY = (unsigned char*)calloc(1, BN_num_bytes(y));
            InitOpt.tEcCurveRec.pbyOrder = (unsigned char*)calloc(1, BN_num_bytes(order));
            if ( unlikely( (NULL == InitOpt.tEcCurveRec.pbyP) ||
                            (NULL == InitOpt.tEcCurveRec.pbyA) ||
                            (NULL == InitOpt.tEcCurveRec.pbyB) ||
                            (NULL == InitOpt.tEcCurveRec.pbyECPointX) ||
                            (NULL == InitOpt.tEcCurveRec.pbyECPointY) ||
                            (NULL == InitOpt.tEcCurveRec.pbyOrder) ) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }

            InitOpt.tEcCurveRec.dwCurveBits = (unsigned int)param_len;
            InitOpt.tEcCurveRec.dwPLen = BN_bn2bin(p, InitOpt.tEcCurveRec.pbyP);
            InitOpt.tEcCurveRec.dwALen = BN_bn2bin(a, InitOpt.tEcCurveRec.pbyA);
            InitOpt.tEcCurveRec.dwBLen = BN_bn2bin(b, InitOpt.tEcCurveRec.pbyB);
            InitOpt.tEcCurveRec.dwECPointXLen = BN_bn2bin(x, InitOpt.tEcCurveRec.pbyECPointX);
            InitOpt.tEcCurveRec.dwECPointYLen = BN_bn2bin(y, InitOpt.tEcCurveRec.pbyECPointY);
            InitOpt.tEcCurveRec.dwOrderLen = BN_bn2bin(order, InitOpt.tEcCurveRec.pbyOrder);
            BN_bn2bin(cofactor, &InitOpt.tEcCurveRec.Cofactor);
            const char * g_ValTestAssociatedData_p = "Some Associated Data to satisfy the various AssetLoad operations, which is also used to initialize the Asset data, and it is must greater than 33 bytes";
            InitOpt.dwAssociatedDataLen = strlen(g_ValTestAssociatedData_p);
            InitOpt.pbyAssociatedData = sfzutf_discard_const(g_ValTestAssociatedData_p);

            ptECHandle = VMF_EC_Init(&InitOpt);
            if(ptECHandle == NULL) {
                printf("[%s:%u] VMF_EC_Init failed.\n", __func__, __LINE__);
                break;
            }
            EC_KEY_set_ex_data(eckey, 0, ptECHandle);
        } while (0);
        free(InitOpt.tEcCurveRec.pbyOrder);
        free(InitOpt.tEcCurveRec.pbyECPointY);
        free(InitOpt.tEcCurveRec.pbyECPointX);
        free(InitOpt.tEcCurveRec.pbyB);
        free(InitOpt.tEcCurveRec.pbyA);
        free(InitOpt.tEcCurveRec.pbyP);

        BN_CTX_end(ctx);
        BN_CTX_free(ctx);
        }

        pPrivateBN = EC_KEY_get0_private_key(eckey);

        tECState.bUsingPrivateKeyBlob = 1;
        tECState.dwPrivateKeyBlobSize = (unsigned int)BN_num_bytes(pPrivateBN);
        tECState.pbyPrivateKeyBlobData = (unsigned char*)calloc(1, tECState.dwPrivateKeyBlobSize);
        if (tECState.pbyPrivateKeyBlobData == NULL) {
            printf("%s():out of memory!\n", __func__);
            return 0;
        }
        tECState.bCheckKeyPair = 1;
        tECState.bIsEcdhKey = 0;
        tECState.iSm2Mode = 0;

        BN_bn2bin(pPrivateBN, tECState.pbyPrivateKeyBlobData);

        tECState.pbyMessageData = sfzutf_discard_const(dgst);
        tECState.dwMessageSize = (unsigned int)dlen;

        if( 0 != VMF_ECDSA_Do_Sign(ptECHandle, &tECState) ) {
            printf("VMF_DSA_Do_Sign failed\n");
            break;
        }

        if(!ECDSA_SIG_set0(ptECSign,
                           BN_bin2bn(tECState.pbySignatureR,
                                     tECState.dwSignatureRSize,
                                     NULL),
                           BN_bin2bn(tECState.pbySignatureS,
                                     tECState.dwSignatureSSize,
                                     NULL)) ) {
            printf("[%s:%u] ECDSA_SIG_set0 fail\n", __func__, __LINE__);
            break;
        }

        pr = ECDSA_SIG_get0_r(ptECSign);
        ps = ECDSA_SIG_get0_s(ptECSign);

        if (unlikely (pr == NULL || ps == NULL) ) {
            printf("[%s:%u] Initialize ret->r or ret->s failed.\n", __func__, __LINE__);
            break;
        }
        *siglen = i2d_ECDSA_SIG(ptECSign, &sig);
        ok = 1;
    }while (0);

    if (!ok) {
        // *pr & *ps will be freed in ECDSA_SIG_free().
        ECDSA_SIG_free(ptECSign);
        ptECSign = NULL;
        ERR_raise(ERR_LIB_EC, EC_R_OPERATION_NOT_SUPPORTED);
        return 0;
    }

    if (tECState.pbySignatureR) {
        free(tECState.pbySignatureR);
        tECState.pbySignatureR = NULL;
        tECState.dwSignatureRSize = 0;
    }
    if (tECState.pbySignatureS) {
        free(tECState.pbySignatureS);
        tECState.pbySignatureS = NULL;
        tECState.dwSignatureRSize = 0;
    }

    return 1;
}

int ECDSA_sign_setup(EC_KEY *eckey, BN_CTX *ctx_in, BIGNUM **kinvp,
                     BIGNUM **rp)
{
    if (eckey->meth->sign_setup != NULL)
        return eckey->meth->sign_setup(eckey, ctx_in, kinvp, rp);
    ERR_raise(ERR_LIB_EC, EC_R_OPERATION_NOT_SUPPORTED);
    return 0;
}
