/*
 * Copyright 2020-2021 The OpenSSL Project Authors. All Rights Reserved.
 *
 * Licensed under the Apache License 2.0 (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://www.openssl.org/source/license.html
 */

#include "internal/deprecated.h" /* to be able to use EC_KEY and EC_GROUP */

#include <openssl/err.h>
#include "crypto/sm2err.h"
#include "crypto/sm2.h"
#include <openssl/ec.h> /* EC_KEY and EC_GROUP functions */

/*
 * SM2 key generation is implemented within ec_generate_key() in
 * crypto/ec/ec_key.c
 */

int ossl_sm2_key_private_check(const EC_KEY *eckey)
{
    int ret = 0;
    BIGNUM *max = NULL;
    const EC_GROUP *group = NULL;
    const BIGNUM *priv_key = NULL, *order = NULL;

    if (eckey == NULL
            || (group = EC_KEY_get0_group(eckey)) == NULL
            || (priv_key = EC_KEY_get0_private_key(eckey)) == NULL
            || (order = EC_GROUP_get0_order(group)) == NULL) {
        ERR_raise(ERR_LIB_SM2, ERR_R_PASSED_NULL_PARAMETER);
        return 0;
    }

    /* range of SM2 private key is [1, n-1) */
    max = BN_dup(order);
    if (max == NULL || !BN_sub_word(max, 1))
        goto end;
    if (BN_cmp(priv_key, BN_value_one()) < 0
        || BN_cmp(priv_key, max) >= 0) {
        ERR_raise(ERR_LIB_SM2, SM2_R_INVALID_PRIVATE_KEY);
        goto end;
    }
    ret = 1;

 end:
    BN_free(max);
    return ret;
}

int SM2_KEY_generate_key_vatics(EC_KEY *eckey, int sm2_mode)
{
    const EC_GROUP *group = NULL;

    if (eckey == NULL) {
        ERR_raise(ERR_LIB_EC, ERR_R_PASSED_NULL_PARAMETER);
        return 0;
    }

    group = EC_KEY_get0_group(eckey);

    if (group == NULL) {
        ERR_raise(ERR_LIB_EC, ERR_R_PASSED_NULL_PARAMETER);
        return 0;
    }

    int ok = 0;
    BIGNUM *priv_key = NULL;
    VMF_EC_STATE_T  tECState;
    BIGNUM *px = NULL;
    BIGNUM *py = NULL;
    BIGNUM *p = NULL;
    BIGNUM *a = NULL;
    BIGNUM *b = NULL;
    BIGNUM *x = NULL;
    BIGNUM *y = NULL;
    BIGNUM *order = NULL;
    BIGNUM *cofactor = NULL;
    BN_CTX *ctx = NULL;
    EC_POINT *pECPointPubKey = NULL;
    VMF_EC_INITOPT_T InitOpt;

    memset(&tECState, 0, sizeof(VMF_EC_STATE_T));
    memset(&InitOpt, 0, sizeof(InitOpt));

    if ((ctx = BN_CTX_new()) == NULL) {
        printf("[%s:%u] BN_CTX_new == NULL.\n", __func__, __LINE__);
        return 0;
    }

    BN_CTX_start(ctx);

    VMF_EC_HANDLE_T* ptHandle = EC_KEY_get_ex_data(eckey, 0);

    do {
        if(!ptHandle){
            const EC_POINT *generator = NULL;
            int param_len;//, len;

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

            ptHandle = VMF_EC_Init(&InitOpt);
            if(ptHandle == NULL) {
                printf("[%s:%u] VMF_EC_Init failed.\n", __func__, __LINE__);
                break;
            }

            EC_KEY_set_ex_data(eckey, 0, ptHandle);
        }

        tECState.dwPublicEccSize = (EC_GROUP_order_bits(EC_KEY_get0_group(eckey))+7)/8;
        tECState.pbyPublicEccX = (unsigned char*)calloc(1, tECState.dwPublicEccSize);
        tECState.pbyPublicEccY = (unsigned char*)calloc(1, tECState.dwPublicEccSize);
        tECState.iSm2Mode = sm2_mode;

        if ( 0 != VMF_ECDSA_GenKeyPair(ptHandle, &tECState) ) {
            break;
        }

        priv_key = BN_CTX_get(ctx);
        BN_bin2bn(tECState.pbyPrivateKeyBlobData, tECState.dwPrivateKeyBlobSize, priv_key);

        ok = EC_KEY_set_private_key(eckey, priv_key);
        if (!ok) {
            printf("[%s:%u] EC_KEY_set_private_key failed\n", __func__, __LINE__);
            break;
        }

        px = BN_CTX_get(ctx);
        py = BN_CTX_get(ctx);
        BN_bin2bn(tECState.pbyPublicEccX, tECState.dwPublicEccSize, px);
        BN_bin2bn(tECState.pbyPublicEccY, tECState.dwPublicEccSize, py);

        pECPointPubKey = EC_POINT_new(group);

        if (!EC_POINT_set_affine_coordinates(group, pECPointPubKey, px, py, NULL)) {
            printf("[%s:%u] EC_POINT_set_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }
        ok = EC_KEY_set_public_key(eckey, pECPointPubKey);
        if (!ok) {
            printf("[%s:%u] EC_KEY_set_public_key failed\n", __func__, __LINE__);
        }
    } while (0);

    if(VMF_EC_Release(ptHandle) < 0) {
        printf("[%s:%u] VMF_EC_Release failed\n", __func__, __LINE__);
    }

    EC_POINT_free(pECPointPubKey);

    if(InitOpt.tEcCurveRec.pbyOrder)
        free(InitOpt.tEcCurveRec.pbyOrder);

    if(InitOpt.tEcCurveRec.pbyECPointY)
        free(InitOpt.tEcCurveRec.pbyECPointY);

    if(InitOpt.tEcCurveRec.pbyECPointX)
        free(InitOpt.tEcCurveRec.pbyECPointX);

    if(InitOpt.tEcCurveRec.pbyB)
        free(InitOpt.tEcCurveRec.pbyB);

    if(InitOpt.tEcCurveRec.pbyA)
        free(InitOpt.tEcCurveRec.pbyA);

    if(InitOpt.tEcCurveRec.pbyP)
        free(InitOpt.tEcCurveRec.pbyP);

    if(tECState.pbyPublicEccX)
        free(tECState.pbyPublicEccX);

    if(tECState.pbyPublicEccY)
        free(tECState.pbyPublicEccY);

    BN_CTX_end(ctx);
    BN_CTX_free(ctx);

    return ok;
}
