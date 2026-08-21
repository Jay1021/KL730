/*
 * Copyright 2002-2020 The OpenSSL Project Authors. All Rights Reserved.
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

/*-
 * returns
 *      1: correct signature
 *      0: incorrect signature
 *     -1: error
 */
int ECDSA_do_verify(const unsigned char *dgst, int dgst_len,
                    const ECDSA_SIG *sig, EC_KEY *eckey)
{
    if (eckey->meth->verify_sig != NULL)
        return eckey->meth->verify_sig(dgst, dgst_len, sig, eckey);
    ERR_raise(ERR_LIB_EC, EC_R_OPERATION_NOT_SUPPORTED);
    return -1;
}

/*-
 * returns
 *      1: correct signature
 *      0: incorrect signature
 *     -1: error
 */
int ECDSA_verify(int type, const unsigned char *dgst, int dgst_len,
                 const unsigned char *sigbuf, int sig_len, EC_KEY *eckey)
{
    if (eckey->meth->verify != NULL)
        return eckey->meth->verify(type, dgst, dgst_len, sigbuf, sig_len,
                                   eckey);
    ERR_raise(ERR_LIB_EC, EC_R_OPERATION_NOT_SUPPORTED);
    return -1;
}

/*-
 * returns
 *      1: correct signature
 *      0: incorrect signature
 *     -1: error
 */
int ECDSA_verify_v(int type, const unsigned char *dgst, int dgst_len,
                 const unsigned char *sigbuf, int sig_len, EC_KEY *eckey)
{
    VMF_EC_HANDLE_T *ptECHandle = NULL;
    VMF_EC_STATE_T  tECState;
    ECDSA_SIG *sig = NULL;
    const EC_GROUP *group = NULL;
    const EC_POINT *pub_key = NULL;
    const BIGNUM *pr = NULL, *ps = NULL;
    BIGNUM *px = NULL, *py = NULL;
    unsigned char* pPublicKey = NULL;
    BN_CTX *ctx = BN_CTX_new();
    unsigned int dwPubLenX = 0, dwPubLenY = 0;
    unsigned int ctx_started = 0;
    int ok = -1;

    memset(&tECState, 0, sizeof(VMF_EC_STATE_T));

    do {
        if((eckey == NULL) || (dgst == NULL) || (dgst_len <= 0) || (sigbuf == NULL) || (sig_len <= 0)) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        BN_CTX_start(ctx);
        ctx_started = 1;

        if ((ptECHandle = EC_KEY_get_ex_data(eckey, 0)) == NULL) {
            //If ex_data is NULL, we get curve information from eckey.
            VMF_EC_INITOPT_T InitOpt;
            BIGNUM *p = NULL;
            BIGNUM *a = NULL;
            BIGNUM *b = NULL;
            BIGNUM *x = NULL;
            BIGNUM *y = NULL;
            BIGNUM *order = NULL;
            BIGNUM *cofactor = NULL;
            const EC_POINT *generator = NULL;
            int param_len;

            memset(&InitOpt, 0, sizeof(InitOpt));

            do {
                group = EC_KEY_get0_group(eckey);
                if(group == NULL) {
                    printf("[%s:%u] EC_KEY_get0_group is NULL! \n", __func__, __LINE__);
                }

                //TODO: NOT sure param_len or len is equal to the length of CurveBits.
                //TODO: Must check.
                param_len = BN_num_bits(EC_GROUP_get0_order(group));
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
        }

        if ((sig = d2i_ECDSA_SIG(NULL, &sigbuf, (long)sig_len)) == NULL) {
            printf("%s(): d2i_ECDSA_SIG failed!\n", __func__);
            break;
        }

        if (!EC_KEY_can_sign(eckey)) {
            printf("%s(): ER curve does not support signing.\n", __func__);
            break;
        }

        pub_key = EC_KEY_get0_public_key(eckey);
        if(pub_key == NULL) {
            printf("%s(): Cannot get public key!\n", __func__);
            break;
        }

        if(group == NULL) {
            group = EC_KEY_get0_group(eckey);
        }

        if(group == NULL) {
            printf("%s(): Cannot get group!\n", __func__);
            break;
        }

        px = BN_CTX_get(ctx);
        py = BN_CTX_get(ctx);

        if (!EC_POINT_get_affine_coordinates(group, pub_key, px, py, ctx)) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        if(BN_num_bytes(px) != BN_num_bytes(py)) {
            printf("%s(): Public key X NOT equal to public key Y!\n", __func__);
            break;
        }

        tECState.pbyPublicEccX = (unsigned char*)calloc(1, BN_num_bytes(px));
        tECState.pbyPublicEccY = (unsigned char*)calloc(1, BN_num_bytes(py));

        dwPubLenX = BN_bn2bin(px, tECState.pbyPublicEccX);
        dwPubLenY = BN_bn2bin(py, tECState.pbyPublicEccY);

        if(dwPubLenX != dwPubLenY) {
            printf("%s(): Public key X NOT equal to public key Y!\n", __func__);
            break;
        }

        tECState.dwPublicEccSize = dwPubLenX;
        tECState.pbyMessageData = sfzutf_discard_const(dgst);
        tECState.dwMessageSize = (unsigned int)dgst_len;

        EC_POINT_point2buf(group, pub_key, EC_KEY_get_conv_form(eckey), &pPublicKey, ctx);

        pr = ECDSA_SIG_get0_r(sig);
        ps = ECDSA_SIG_get0_s(sig);
        tECState.pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        tECState.pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        if ( unlikely ( (tECState.pbySignatureR == NULL) ||
                        (tECState.pbySignatureS == NULL) ) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        tECState.dwSignatureRSize = BN_bn2bin(pr, tECState.pbySignatureR);
        tECState.dwSignatureSSize = BN_bn2bin(ps, tECState.pbySignatureS);

        ok = VMF_ECDSA_Do_Verify(ptECHandle, &tECState);

        if(ok == 0) {
            printf("VMF_ECDSA_Verify failed.\n");
            break;
        } else if (ok < 0) {
            printf("VMF_ECDSA_Verify error.\n");
            break;
        }
    } while(0);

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

    BN_CTX_end(ctx);
    BN_CTX_free(ctx);

    return ok;
}

