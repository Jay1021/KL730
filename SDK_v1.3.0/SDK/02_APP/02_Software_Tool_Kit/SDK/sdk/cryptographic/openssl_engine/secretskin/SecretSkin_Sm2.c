#include <string.h>
#include "SecretSkin_Sm2.h"

#ifndef OPENSSL_NO_SM2

EVP_PKEY_METHOD* SecretSkin_sm2_md = NULL;

/*
static EC_GROUP *create_EC_group(const char *p_hex, const char *a_hex,
                                 const char *b_hex, const char *x_hex,
                                 const char *y_hex, const char *order_hex,
                                 const char *cof_hex)
{
    BIGNUM *p = NULL;
    BIGNUM *a = NULL;
    BIGNUM *b = NULL;
    BIGNUM *g_x = NULL;
    BIGNUM *g_y = NULL;
    BIGNUM *order = NULL;
    BIGNUM *cof = NULL;
    EC_POINT *generator = NULL;
    EC_GROUP *group = NULL;
    int ret = 0;

    group = EC_GROUP_new_curve_GFp(p, a, b, NULL);

    generator = EC_POINT_new(group);

    if (!TEST_true(BN_hex2bn(&g_x, x_hex))
            || !TEST_true(BN_hex2bn(&g_y, y_hex))
            || !TEST_true(EC_POINT_set_affine_coordinates(group, generator, g_x,
                                                          g_y, NULL)))
        goto done;

    if (!TEST_true(BN_hex2bn(&order, order_hex))
            || !TEST_true(BN_hex2bn(&cof, cof_hex))
            || !TEST_true(EC_GROUP_set_generator(group, generator, order, cof)))
        goto done;

    ret = 1;
done:
    BN_free(p);
    BN_free(a);
    BN_free(b);
    BN_free(g_x);
    BN_free(g_y);
    EC_POINT_free(generator);
    BN_free(order);
    BN_free(cof);
    if (!ret) {
        EC_GROUP_free(group);
        group = NULL;
    }

    return group;
}
*/

int SecretSkin_sm2_init(EVP_PKEY_CTX *ctx)
{
    TSM2Info *ptSM2Info = NULL;
    VMF_SM2_INITOPT_T   tInitOpt;
    const char * pszValTestAssociatedData_p = "Some Associated Data to satisfy the various AssetLoad operations, which is also used to initialize the Asset data, and it is must greater than 33 bytes";
    int ret = 0;

    do {
        if( unlikely(ctx == NULL) ) {
            printf("[%s:%s:%u] ctx == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }

        if((ptSM2Info = (TSM2Info*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            ptSM2Info = (TSM2Info *)calloc(1, sizeof(TSM2Info));
            if ( unlikely(ptSM2Info == NULL) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }

            EVP_PKEY_CTX_set_data(ctx, ptSM2Info);
        }
        //ptSM2InfoTemp = ptSM2Info ? ptSM2Info : ptSM2InfoNew;

        //pKey = EVP_PKEY_CTX_get0_pkey(ctx);
        //if(pKey == NULL) {
        //    printf("[%s:%s:%u] pKey == NULL!\n", __func__, __FILE__, __LINE__);
        //    break;
        //}

        //memset(&tInitOpt, 0, sizeof(tInitOpt));
        //if(EVP_PKEY_size(pKey) == 256) {
            tInitOpt.tSm2CurveRec.pbyP = sfzutf_discard_const(ECurve_SM2_Fp_256_p);
            tInitOpt.tSm2CurveRec.pbyA = sfzutf_discard_const(ECurve_SM2_Fp_256_a);
            tInitOpt.tSm2CurveRec.pbyB = sfzutf_discard_const(ECurve_SM2_Fp_256_b);
            tInitOpt.tSm2CurveRec.pbyECPointX = sfzutf_discard_const(ECurve_SM2_Fp_256_Gx);
            tInitOpt.tSm2CurveRec.pbyECPointY = sfzutf_discard_const(ECurve_SM2_Fp_256_Gy);
            tInitOpt.tSm2CurveRec.pbyOrder = sfzutf_discard_const(ECurve_SM2_Fp_256_n);
            tInitOpt.tSm2CurveRec.dwCurveBits = 256;
            tInitOpt.tSm2CurveRec.dwPLen = sizeof(ECurve_SM2_Fp_256_p);
            tInitOpt.tSm2CurveRec.dwALen = sizeof(ECurve_SM2_Fp_256_a);
            tInitOpt.tSm2CurveRec.dwBLen = sizeof(ECurve_SM2_Fp_256_b);
            tInitOpt.tSm2CurveRec.dwECPointXLen = sizeof(ECurve_SM2_Fp_256_Gx);
            tInitOpt.tSm2CurveRec.dwECPointYLen = sizeof(ECurve_SM2_Fp_256_Gy);
            tInitOpt.tSm2CurveRec.dwOrderLen = sizeof(ECurve_SM2_Fp_256_n);
            tInitOpt.tSm2CurveRec.Cofactor = 1;
/*        } else if(EVP_PKEY_size(pKey) == 192) {
            tInitOpt.tSm2CurveRec.pbyP = sfzutf_discard_const(ECurve_SM2_Fp_192_p);
            tInitOpt.tSm2CurveRec.pbyA = sfzutf_discard_const(ECurve_SM2_Fp_192_a);
            tInitOpt.tSm2CurveRec.pbyB = sfzutf_discard_const(ECurve_SM2_Fp_192_b);
            tInitOpt.tSm2CurveRec.pbyECPointX = sfzutf_discard_const(ECurve_SM2_Fp_192_Gx);
            tInitOpt.tSm2CurveRec.pbyECPointY = sfzutf_discard_const(ECurve_SM2_Fp_192_Gy);
            tInitOpt.tSm2CurveRec.pbyOrder = sfzutf_discard_const(ECurve_SM2_Fp_192_n);
            tInitOpt.tSm2CurveRec.dwCurveBits = 192;
            tInitOpt.tSm2CurveRec.dwPLen = sizeof(ECurve_SM2_Fp_192_p);
            tInitOpt.tSm2CurveRec.dwALen = sizeof(ECurve_SM2_Fp_192_a);
            tInitOpt.tSm2CurveRec.dwBLen = sizeof(ECurve_SM2_Fp_192_b);
            tInitOpt.tSm2CurveRec.dwECPointXLen = sizeof(ECurve_SM2_Fp_192_Gx);
            tInitOpt.tSm2CurveRec.dwECPointYLen = sizeof(ECurve_SM2_Fp_192_Gy);
            tInitOpt.tSm2CurveRec.dwOrderLen = sizeof(ECurve_SM2_Fp_192_n);
            tInitOpt.tSm2CurveRec.Cofactor = 1;
        } else {
            printf("[%s:%s:%u] PKEY_size wrong(%u). In SM2 mode, PKEY_size must be 256 or 192.\n", __func__, __FILE__, __LINE__, EVP_PKEY_size(pKey));
            break;
        }
*/

        tInitOpt.dwAssociatedDataLen = strlen(pszValTestAssociatedData_p);
        tInitOpt.pbyAssociatedData = sfzutf_discard_const(pszValTestAssociatedData_p);

        if( (ptSM2Info->ptHandle = VMF_SM2_Init(&tInitOpt)) == NULL) {
            printf("[%s:%s:%u] VMF_SM2_Init failed.\n", __func__, __FILE__, __LINE__);
            break;
        }
        
        ret = 1;
    } while(0);

    if (!ret) {
        EVP_PKEY_CTX_set_data(ctx, NULL);
        free(ptSM2Info);
    }

    return ret;
}

static int SecretSkin_sm2_copy(EVP_PKEY_CTX *dst, EVP_PKEY_CTX *src)
{
    TSM2Info *ptSM2InfoSrc = NULL;
    TSM2Info *ptSM2InfoDst = NULL;
    int ret = 0;

    do {
        if (src == NULL || dst == NULL) {
            printf("[%s:%s:%u] src(%p) or dst(%p) cannot be NULL.\n", __func__, __FILE__, __LINE__, (void*)src, (void*)dst);
            break;
        }

        ptSM2InfoSrc = (TSM2Info*)EVP_PKEY_CTX_get_data(src);
        if (ptSM2InfoSrc == NULL) {
            printf("[%s:%s:%u] bad src ctx(%p), ptSM2InfoSrc is NULL.\n", __func__, __FILE__, __LINE__, (void*)src);
            break;
        }

        ptSM2InfoDst = (TSM2Info *)calloc(1, sizeof(TSM2Info));
        if (ptSM2InfoDst == NULL) {
            printf("[%s:%s:%u] failed to allocate memory.\n", __func__, __FILE__, __LINE__);
            break;
        }
        memcpy(ptSM2InfoDst, ptSM2InfoSrc, sizeof(TSM2Info));

        EVP_PKEY_CTX_set_data(dst, (void *)ptSM2InfoDst);
        
        ret = 1;
    } while(0);

    return ret;
}

static int SecretSkin_sm2_generate_key(EVP_PKEY_CTX *ctx, EVP_PKEY *pkey)
{
    TSM2Info *ptSM2Info = NULL;
    VMF_SM2_STATE_T *ptSM2State = NULL;
    EVP_SM2_KEY *pSM2Key = NULL;
    int ret = 0;

    do {
        if( unlikely( (ctx == NULL) ||
                        ((ptSM2Info = EVP_PKEY_CTX_get_data(ctx)) == NULL))) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        ptSM2State = &ptSM2Info->tSM2State;

        if (ptSM2State->pbyPrivateData) {
            free(ptSM2State->pbyPrivateData);
            ptSM2State->pbyPrivateData = NULL;
            ptSM2State->dwPrivateDataSize = 0;
        }
        if (ptSM2State->pbyPublicX) {
            free(ptSM2State->pbyPublicX);
            ptSM2State->pbyPublicX = NULL;
            ptSM2State->dwPublicSize = 0;
        }
        if (ptSM2State->pbyPublicY) {
            free(ptSM2State->pbyPublicY);
            ptSM2State->pbyPublicY = NULL;
            ptSM2State->dwPublicSize = 0;
        }
/*
        EVP_PKEY *pCurKey = NULL;
        pCurKey = EVP_PKEY_CTX_get0_pkey(ctx);
        if(pCurKey == NULL) {
            printf("[%s:%s:%u] pCurKey == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }
*/

        //TODO: Replace hard code key size.
        ptSM2State->dwPublicSize = 32;//(EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        ptSM2State->pbyPublicX = (unsigned char*)calloc(1, ptSM2State->dwPublicSize);
        ptSM2State->pbyPublicY = (unsigned char*)calloc(1, ptSM2State->dwPublicSize);

        if ( 0 != VMF_SM2_GenKeyPair(ptSM2Info->ptHandle, ptSM2State) ) {
            printf("[%s:%u] VMF_SM2_GenKeyPair failed.\n", __func__, __LINE__);
            break;
        }

/*
        EC_KEY *pSM2Key = NULL;
        pSM2Key = EC_KEY_new();
*/
        pSM2Key = (EVP_SM2_KEY *)calloc(1, sizeof(EVP_SM2_KEY));

        if(pSM2Key == NULL) {
            printf("[%s:%u] Allocate EVP_SM2_KEY failed.\n", __func__, __LINE__);
            break;
        }
/*
        BIGNUM *pBNprivkey = NULL;
        BIGNUM *pBNPublicX = NULL;
        BIGNUM *pBNPublicY = NULL;
        pBNprivkey = BN_new();
        pBNPublicX = BN_new();
        pBNPublicY = BN_new();

        BN_bin2bn(ptSM2State->pbyPrivateKeyBlobData, ptSM2State->dwPrivateKeyBlobSize, pBNprivkey);

        if(EC_KEY_set_private_key(pSM2Key, pBNprivkey) != 0) {
            printf("[%s:%u] EC_KEY_set_private_key failed.\n", __func__, __LINE__);
            break;
        }

        BN_bin2bn(ptSM2State->pbyPublicX, ptSM2State->dwPublicSize, pBNPublicX);
        BN_bin2bn(ptSM2State->pbyPublicY, ptSM2State->dwPublicSize, pBNPublicY);
        //pSM2Key = (EVP_SM2_KEY *)calloc(1, sizeof(EVP_SM2_KEY));
        EC_KEY_set_private_key()
*/
        pSM2Key->privkey = calloc(1, ptSM2State->dwPrivateKeyBlobSize);
        memcpy(pSM2Key->privkey, ptSM2State->pbyPrivateKeyBlobData, ptSM2State->dwPrivateKeyBlobSize);
        memcpy(pSM2Key->pubkeyX, ptSM2State->pbyPublicX, ptSM2State->dwPublicSize);
        memcpy(pSM2Key->pubkeyY, ptSM2State->pbyPublicY, ptSM2State->dwPublicSize);

        if(EVP_PKEY_assign(pkey, EVP_PKEY_SM2, pSM2Key) <= 0) {
            printf("[%s:%u] EVP_PKEY_assign failed.\n", __func__, __LINE__);
            break;
        }

        ret = 1;
    } while(0);

    if (!ret) {
        if(pSM2Key) {
            free(pSM2Key);
            pSM2Key = NULL;
        }
    }

    return ret;
}

static int SecretSkin_sm2_compute_key(EVP_PKEY_CTX *ctx, unsigned char *pSecret, size_t *pSecretlen)
{
    TSM2Info *ptSM2Info = NULL;
    VMF_SM2_STATE_T tSM2State;
    EVP_PKEY *pKey = NULL;
    EVP_PKEY *pPeerKey = NULL;
    EC_KEY *pECKey = NULL;
    EC_KEY *pECPeerKey = NULL;
    const BIGNUM *pPrivateBN = NULL;
    const EC_POINT *pPubkey = NULL;
    const EC_POINT *pPeerPubkey = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_GROUP *pPeerKeyGroup = NULL;
    BIGNUM *pPublicX = NULL, *pPublicY = NULL;
    BIGNUM *pPeerX = NULL, *pPeerY = NULL;
    BN_CTX *pBNctx = NULL;
    unsigned int dwPubLenX = 0, dwPubLenY = 0;
    unsigned int dwPeerPubLenX = 0, dwPeerPubLenY = 0;
    unsigned int ctx_started = 0;
    int ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if(ctx == NULL) {
            printf("%s(): EVP_PKEY input error!\n", __func__);
            return 0;
        }

        if(pSecretlen == NULL) {
            printf("%s(): pSecretlen is NULL!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if(pSecret == NULL) {
            *pSecretlen = 2*((EVP_PKEY_bits(pKey)+7)/8);
            return 1;
        }

        if((pPeerKey = EVP_PKEY_CTX_get0_peerkey(ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_CTX_get0_peerkey failed.\n", __func__, __LINE__);
            return 0;
        }

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pECPeerKey = (EC_KEY*)EVP_PKEY_get0(pPeerKey)) == NULL) {
            printf("%s(): Getting EC_KEY peerkey from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pPrivateBN = EC_KEY_get0_private_key(pECKey)) == NULL) {
            printf("%s(): EC_KEY_get0_private_key failed!\n", __func__);
            return 0;
        }

        if((pPubkey = EC_KEY_get0_public_key(pECKey)) == NULL) {
            printf("%s(): EC_KEY_get0_public_key for public key failed!\n", __func__);
            return 0;
        }

        if((pPeerPubkey = EC_KEY_get0_public_key(pECPeerKey)) == NULL) {
            printf("%s(): EC_KEY_get0_public_key for peer public key failed!\n", __func__);
            return 0;
        }

        if((pBNctx = BN_CTX_new()) == NULL) {
            printf("[%s:%u] BN_CTX_new failed.\n", __func__, __LINE__);
            return 0;
        }

        tSM2State.dwPrivateDataSize = (unsigned int)BN_num_bytes(pPrivateBN);
        tSM2State.pbyPrivateData = (unsigned char*)calloc(1, tSM2State.dwPrivateDataSize);
        if (tSM2State.pbyPrivateData == NULL) {
            printf("%s():out of memory!\n", __func__);
            break;
        }

        BN_bn2bin(pPrivateBN, tSM2State.pbyPrivateData);

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("[%s:%u] EC_KEY_get0_group == NULL.\n", __func__, __LINE__);
            break;
        }

        if((pPeerKeyGroup = EC_KEY_get0_group(pECPeerKey)) == NULL) {
            printf("[%s:%u] EC_KEY_get0_group == NULL.\n", __func__, __LINE__);
            break;
        }

        BN_CTX_start(pBNctx);
        ctx_started = 1;

        // Set local public key into tSM2State
        pPublicX = BN_CTX_get(pBNctx);
        pPublicY = BN_CTX_get(pBNctx);

        if (!EC_POINT_get_affine_coordinates(pGroup, pPubkey, pPublicX, pPublicY, pBNctx)) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        if(BN_num_bytes(pPublicX) != BN_num_bytes(pPublicY)) {
            printf("%s(): The BN length of local public key X is NOT equal to Y!\n", __func__);
            break;
        }

        tSM2State.pbyPublicX = (unsigned char*)calloc(1, BN_num_bytes(pPublicX));
        tSM2State.pbyPublicY = (unsigned char*)calloc(1, BN_num_bytes(pPublicY));

        dwPubLenX = BN_bn2bin(pPublicX, tSM2State.pbyPublicX);
        dwPubLenY = BN_bn2bin(pPublicY, tSM2State.pbyPublicY);

        if(dwPubLenX != dwPubLenY) {
            printf("%s(): The length of local public key X is NOT equal to Y!\n", __func__);
            break;
        } else {
            tSM2State.dwPublicSize = dwPubLenX;
        }

        //Set outside public key into tSM2State
        pPeerX = BN_CTX_get(pBNctx);
        pPeerY = BN_CTX_get(pBNctx);

        if (!EC_POINT_get_affine_coordinates(pPeerKeyGroup, pPeerPubkey, pPeerX, pPeerY, pBNctx)) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        if(BN_num_bytes(pPeerX) != BN_num_bytes(pPeerY)) {
            printf("%s(): The BN length of outside public key X is NOT equal to Y!\n", __func__);
            break;
        }

        tSM2State.pbyPeerPublicX = (unsigned char*)calloc(1, BN_num_bytes(pPeerX));
        tSM2State.pbyPeerPublicY = (unsigned char*)calloc(1, BN_num_bytes(pPeerY));

        dwPeerPubLenX = BN_bn2bin(pPeerX, tSM2State.pbyPeerPublicX);
        dwPeerPubLenY = BN_bn2bin(pPeerY, tSM2State.pbyPeerPublicY);

        if(dwPeerPubLenX != dwPeerPubLenY) {
            printf("%s(): The length of outside public key X is NOT equal to Y!\n", __func__);
            break;
        } else {
            tSM2State.dwPeerPublicSize = dwPeerPubLenX;
        }

        // Generate Shared secret
        if ( 0 != VMF_SM2_Compute_Key(ptSM2Info->ptHandle, &tSM2State) ) {
            printf("[%s:%u] VMF_SM2_Compute_Key failed.\n", __func__, __LINE__);
            break;
        }

        if((tSM2State.dwSharedSecretSize == 0) || (tSM2State.pbySharedSecret == NULL)) {
            printf("[%s:%u] Generate shared secret failed.\n", __func__, __LINE__);
            break;
        }

        *pSecretlen = tSM2State.dwSharedSecretSize;
        memcpy(pSecret, tSM2State.pbySharedSecret, tSM2State.dwSharedSecretSize);

        free(tSM2State.pbySharedSecret);
        tSM2State.pbySharedSecret = NULL;
        tSM2State.dwSharedSecretSize = 0;

        ret = 1;
    } while(0);

    if (ctx_started) {
        ctx_started = 0;
        BN_CTX_end(pBNctx);
    }
    BN_CTX_free(pBNctx);

    if(tSM2State.pbyPrivateData) {
        free(tSM2State.pbyPrivateData);
        tSM2State.pbyPrivateData = NULL;
        tSM2State.dwPrivateDataSize = 0;
    }

    if(tSM2State.pbyPublicX || tSM2State.pbyPublicY) {
        if(tSM2State.pbyPublicX) {
            free(tSM2State.pbyPublicX);
            tSM2State.pbyPublicX = NULL;
        }
        if(tSM2State.pbyPublicY) {
            free(tSM2State.pbyPublicY);
            tSM2State.pbyPublicY = NULL;
        }
        tSM2State.dwPublicSize = 0;
    }

    if(tSM2State.pbyPeerPublicX || tSM2State.pbyPeerPublicY) {
        if(tSM2State.pbyPeerPublicX) {
            free(tSM2State.pbyPeerPublicX);
            tSM2State.pbyPeerPublicX = NULL;
        }
        if(tSM2State.pbyPeerPublicY) {
            free(tSM2State.pbyPeerPublicY);
            tSM2State.pbyPeerPublicY = NULL;
        }
        tSM2State.dwPeerPublicSize = 0;
    }

    return ret;
}

static int SecretSkin_sm2_sign(EVP_PKEY_CTX *ctx, unsigned char *sig, size_t *siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const BIGNUM *pPrivateBN = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_POINT *pPublicPT = NULL;
    BN_CTX *new_ctx = NULL;
    BIGNUM *x = NULL, *y = NULL;
    BIGNUM *sr = NULL, *ss = NULL;
    ECDSA_SIG *pEcdsaSig = NULL;
    int sigleni = 0, ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if(ctx == NULL) {
            printf("%s(): EVP_PKEY input error!\n", __func__);
            return 0;
        }

        if(tbs == NULL) {
            printf("%s(): input data == NULL\n", __func__);
            return 0;
        }

        if(tbslen == 0) {
            printf("%s(): input data length == 0\n", __func__);
            return 0;
        }

        if(siglen == NULL) {
            printf("%s(): siglen input == NULL!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        ptHandle = ptSM2Info->ptHandle;

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if(sig == NULL) {
            *siglen = EVP_PKEY_size(pKey);
            return 1;
        }

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        pPrivateBN =  EC_KEY_get0_private_key(pECKey);

        tSM2State.dwPrivateDataSize = BN_num_bytes(pPrivateBN);
        tSM2State.pbyPrivateData = (unsigned char*)calloc(1, tSM2State.dwPrivateDataSize);

        if (tSM2State.pbyPrivateData == NULL) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(pPrivateBN, tSM2State.pbyPrivateData);

        pPublicPT = EC_KEY_get0_public_key(pECKey);
        new_ctx = BN_CTX_new();
        BN_CTX_start(new_ctx);
        x = BN_CTX_get(new_ctx);
        y = BN_CTX_get(new_ctx);
        if (x == NULL || y == NULL) {
            printf("%s(): Initialize x or y failed!\n", __func__);
            break;
        }

        if(EC_POINT_get_affine_coordinates(pGroup, pPublicPT, x, y, new_ctx) <= 0) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        tSM2State.dwPublicSize = (EC_GROUP_order_bits(EC_KEY_get0_group(pECKey))+7)/8;
        tSM2State.pbyPublicX = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        tSM2State.pbyPublicY = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        BN_bn2bin(x, tSM2State.pbyPublicX);
        BN_bn2bin(y, tSM2State.pbyPublicY);

        tSM2State.pbyMessageData = sfzutf_discard_const(tbs);
        tSM2State.dwMessageSize = tbslen;
        tSM2State.pbyUserIdentity = sfzutf_discard_const(ECurve_SM2_Fp256_UserIdentity);
        tSM2State.dwUserIdentityLen = sizeof(ECurve_SM2_Fp256_UserIdentity);

        if( 0 != VMF_SM2_Sign(ptHandle, &tSM2State) ) {
            printf("%s(): VMF_SM2_Sign failed\n", __func__);
            break;
        }

        sr = BN_bin2bn(tSM2State.pbySignatureR, tSM2State.dwSignatureRSize, NULL);
        ss = BN_bin2bn(tSM2State.pbySignatureS, tSM2State.dwSignatureSSize, NULL);
        if (sr == NULL || ss == NULL) {
            printf("%s(): Initialize singnature r or s failed!\n", __func__);
            break;
        }

        pEcdsaSig = ECDSA_SIG_new();

        if( !ECDSA_SIG_set0(pEcdsaSig, sr, ss) ) {
            printf("%s(): ECDSA_SIG_set0 fail!\n", __func__);
            break;
        }

        sigleni = i2d_ECDSA_SIG(pEcdsaSig, &sig);
        if (sigleni < 0) {
            printf("%s(): siglen < 0.\n", __func__);
            break;
        }

        *siglen = (unsigned int)sigleni;
        ret = 1;
    }while (0);

    if(tSM2State.pbyPrivateData) {
        free(tSM2State.pbyPrivateData);
        tSM2State.pbyPrivateData = NULL;
    }

    if(tSM2State.pbyPublicX || tSM2State.pbyPublicY) {
        if(tSM2State.pbyPublicX){
            free(tSM2State.pbyPublicX);
            tSM2State.pbyPublicX = NULL;
        }
        if(tSM2State.pbyPublicY) {
            free(tSM2State.pbyPublicY);
            tSM2State.pbyPublicY = NULL;
        }
        tSM2State.dwPublicSize = 0;
    }

    if(tSM2State.pbySignatureR) {
        free(tSM2State.pbySignatureR);
        tSM2State.pbySignatureR = NULL;
        tSM2State.dwSignatureRSize = 0;
    }

    if(tSM2State.pbySignatureS) {
        free(tSM2State.pbySignatureS);
        tSM2State.pbySignatureS = NULL;
        tSM2State.dwSignatureSSize = 0;
    }

    if(pEcdsaSig)
        ECDSA_SIG_free(pEcdsaSig);
    // x & y is obtained from CTX by BN_CTX_get() , and they should be freed by BN_CTX_free().
    // BN_clear_free(x);
    // BN_clear_free(y);
    BN_free(sr);
    BN_free(ss);

    BN_CTX_end(new_ctx);
    BN_CTX_free(new_ctx);

    return ret;
}

static int SecretSkin_sm2_verify(EVP_PKEY_CTX *ctx, const unsigned char *sig, size_t siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T* ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_POINT *pPublicPT = NULL;
    ECDSA_SIG *pEcdsaSig = NULL;
    BN_CTX *new_ctx = NULL;
    BIGNUM *x = NULL, *y = NULL;
    const BIGNUM *pr = NULL, *ps = NULL;
    int ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if((ctx == NULL) || (sig == NULL) ||(siglen == 0) ||
            (tbs == NULL) || (tbslen == 0)) {
            printf("%s(): Input error!\n", __func__);
            break;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            break;
        }

        ptHandle = ptSM2Info->ptHandle;

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        pPublicPT = EC_KEY_get0_public_key(pECKey);
        new_ctx = BN_CTX_new();
        BN_CTX_start(new_ctx);
        x = BN_CTX_get(new_ctx);
        y = BN_CTX_get(new_ctx);
        if (x == NULL || y == NULL) {
            printf("%s(): Initialize x or y failed!\n", __func__);
            break;
        }

        if(EC_POINT_get_affine_coordinates(pGroup, pPublicPT, x, y, new_ctx) <= 0) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        tSM2State.dwPublicSize = (EC_GROUP_order_bits(EC_KEY_get0_group(pECKey))+7)/8;
        tSM2State.pbyPublicX = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        tSM2State.pbyPublicY = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        BN_bn2bin(x, tSM2State.pbyPublicX);
        BN_bn2bin(y, tSM2State.pbyPublicY);

        if ((pEcdsaSig = d2i_ECDSA_SIG(NULL, &sig, (long)siglen)) == NULL) {
            printf("%s(): d2i_ECDSA_SIG failed\n", __func__);
            break;
        }

        ECDSA_SIG_get0(pEcdsaSig, &pr, &ps);
        tSM2State.pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        tSM2State.pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        tSM2State.dwSignatureRSize = BN_bn2bin(pr, tSM2State.pbySignatureR);
        tSM2State.dwSignatureSSize = BN_bn2bin(ps, tSM2State.pbySignatureS);
        tSM2State.pbyMessageData = sfzutf_discard_const(tbs);
        tSM2State.dwMessageSize = tbslen;
        tSM2State.pbyUserIdentity = sfzutf_discard_const(ECurve_SM2_Fp256_UserIdentity);
        tSM2State.dwUserIdentityLen = sizeof(ECurve_SM2_Fp256_UserIdentity);

        if((ret = VMF_SM2_Verify(ptHandle, &tSM2State)) != 0) {
            if(ret == -18) {
                printf("%s(): SM2 verify failed\n", __func__);
            } else {
                printf("%s(): An error occured when doing SM2 verify.\n", __func__);
            }
            break;
        }

        ret = 1;
    }while (0);

    ECDSA_SIG_free(pEcdsaSig);

    if(tSM2State.pbyPublicX || tSM2State.pbyPublicY) {
        if(tSM2State.pbyPublicX){
            free(tSM2State.pbyPublicX);
            tSM2State.pbyPublicX = NULL;
        }
        if(tSM2State.pbyPublicY) {
            free(tSM2State.pbyPublicY);
            tSM2State.pbyPublicY = NULL;
        }
        tSM2State.dwPublicSize = 0;
    }

    if(tSM2State.pbySignatureR) {
        free(tSM2State.pbySignatureR);
        tSM2State.pbySignatureR = NULL;
        tSM2State.dwSignatureRSize = 0;
    }

    if(tSM2State.pbySignatureS) {
        free(tSM2State.pbySignatureS);
        tSM2State.pbySignatureS = NULL;
        tSM2State.dwSignatureSSize = 0;
    }

    BN_CTX_end(new_ctx);
    BN_CTX_free(new_ctx);

    return ret;
}

static int SecretSkin_sm2_do_sign(EVP_MD_CTX *ctx, unsigned char *sig, size_t *siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    EVP_PKEY_CTX *pPkeyctx = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const BIGNUM *pPrivateBN = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_POINT *pPublicPT = NULL;
    BN_CTX *new_ctx = NULL;
    BIGNUM *x = NULL, *y = NULL;
    BIGNUM *sr = NULL, *ss = NULL;
    ECDSA_SIG *pEcdsaSig = NULL;
    int sigleni = 0, ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if(ctx == NULL) {
            printf("%s(): EVP_PKEY input error!\n", __func__);
            return 0;
        }

        if(tbs == NULL) {
            printf("%s(): input data == NULL\n", __func__);
            return 0;
        }

        if(tbslen == 0) {
            printf("%s(): input data length == 0\n", __func__);
            return 0;
        }

        if(siglen == NULL) {
            printf("%s(): siglen input == NULL!\n", __func__);
            return 0;
        }

        if((pPkeyctx = EVP_MD_CTX_pkey_ctx(ctx)) == NULL) {
            printf("%s(): EVP_MD_CTX_pkey_ctx error!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(pPkeyctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        ptHandle = ptSM2Info->ptHandle;

        if ((pKey = EVP_PKEY_CTX_get0_pkey(pPkeyctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if(sig == NULL) {
            *siglen = EVP_PKEY_size(pKey);
            return 1;
        }

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        pPrivateBN =  EC_KEY_get0_private_key(pECKey);

        tSM2State.dwPrivateDataSize = BN_num_bytes(pPrivateBN);
        tSM2State.pbyPrivateData = (unsigned char*)calloc(1, tSM2State.dwPrivateDataSize);

        if (tSM2State.pbyPrivateData == NULL) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(pPrivateBN, tSM2State.pbyPrivateData);

        pPublicPT = EC_KEY_get0_public_key(pECKey);
        new_ctx = BN_CTX_new();
        BN_CTX_start(new_ctx);
        x = BN_CTX_get(new_ctx);
        y = BN_CTX_get(new_ctx);
        if (x == NULL || y == NULL) {
            printf("%s(): Initialize x or y failed!\n", __func__);
            break;
        }

        if(EC_POINT_get_affine_coordinates(pGroup, pPublicPT, x, y, new_ctx) <= 0) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        tSM2State.dwPublicSize = (EC_GROUP_order_bits(EC_KEY_get0_group(pECKey))+7)/8;
        tSM2State.pbyPublicX = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        tSM2State.pbyPublicY = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        BN_bn2bin(x, tSM2State.pbyPublicX);
        BN_bn2bin(y, tSM2State.pbyPublicY);

        tSM2State.pbyMessageData = sfzutf_discard_const(tbs);
        tSM2State.dwMessageSize = tbslen;
        tSM2State.pbyUserIdentity = sfzutf_discard_const(ECurve_SM2_Fp256_UserIdentity);
        tSM2State.dwUserIdentityLen = sizeof(ECurve_SM2_Fp256_UserIdentity);

        if( 0 != VMF_SM2_Do_Sign(ptHandle, &tSM2State) ) {
            printf("%s(): VMF_SM2_Sign failed\n", __func__);
            break;
        }

        sr = BN_bin2bn(tSM2State.pbySignatureR, tSM2State.dwSignatureRSize, NULL);
        ss = BN_bin2bn(tSM2State.pbySignatureS, tSM2State.dwSignatureSSize, NULL);
        if (sr == NULL || ss == NULL) {
            printf("%s(): Initialize singnature r or s failed!\n", __func__);
            break;
        }

        pEcdsaSig = ECDSA_SIG_new();

        if( !ECDSA_SIG_set0(pEcdsaSig, sr, ss) ) {
            printf("%s(): ECDSA_SIG_set0 fail!\n", __func__);
            break;
        }

        sigleni = i2d_ECDSA_SIG(pEcdsaSig, &sig);
        if (sigleni < 0) {
            printf("%s(): siglen < 0.\n", __func__);
            break;
        }

        *siglen = (unsigned int)sigleni;
        ret = 1;
    }while (0);

    if(tSM2State.pbyPrivateData) {
        free(tSM2State.pbyPrivateData);
        tSM2State.pbyPrivateData = NULL;
    }

    if(tSM2State.pbyPublicX || tSM2State.pbyPublicY) {
        if(tSM2State.pbyPublicX){
            free(tSM2State.pbyPublicX);
            tSM2State.pbyPublicX = NULL;
        }
        if(tSM2State.pbyPublicY) {
            free(tSM2State.pbyPublicY);
            tSM2State.pbyPublicY = NULL;
        }
        tSM2State.dwPublicSize = 0;
    }

    if(tSM2State.pbySignatureR) {
        free(tSM2State.pbySignatureR);
        tSM2State.pbySignatureR = NULL;
        tSM2State.dwSignatureRSize = 0;
    }

    if(tSM2State.pbySignatureS) {
        free(tSM2State.pbySignatureS);
        tSM2State.pbySignatureS = NULL;
        tSM2State.dwSignatureSSize = 0;
    }

    if(pEcdsaSig)
        ECDSA_SIG_free(pEcdsaSig);
    // x & y is obtained from CTX by BN_CTX_get() , and they should be freed by BN_CTX_free().
    // BN_clear_free(x);
    // BN_clear_free(y);

    BN_free(sr);
    BN_free(ss);

    BN_CTX_end(new_ctx);
    BN_CTX_free(new_ctx);

    return ret;
}

static int SecretSkin_sm2_do_verify(EVP_MD_CTX *ctx, const unsigned char *sig, size_t siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T* ptHandle = NULL;
    EVP_PKEY_CTX *pPkeyctx = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_POINT *pPublicPT = NULL;
    ECDSA_SIG *pEcdsaSig = NULL;
    BN_CTX *new_ctx = NULL;
    BIGNUM *x = NULL, *y = NULL;
    const BIGNUM *pr = NULL, *ps = NULL;
    int ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if((ctx == NULL) || (sig == NULL) ||(siglen == 0) ||
            (tbs == NULL) || (tbslen == 0)) {
            printf("%s(): Input error!\n", __func__);
            break;
        }

        if((pPkeyctx = EVP_MD_CTX_pkey_ctx(ctx)) == NULL) {
            printf("%s(): EVP_MD_CTX_pkey_ctx error!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(pPkeyctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            break;
        }

        ptHandle = ptSM2Info->ptHandle;

        if ((pKey = EVP_PKEY_CTX_get0_pkey(pPkeyctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        pPublicPT = EC_KEY_get0_public_key(pECKey);
        new_ctx = BN_CTX_new();
        BN_CTX_start(new_ctx);
        x = BN_CTX_get(new_ctx);
        y = BN_CTX_get(new_ctx);
        if (x == NULL || y == NULL) {
            printf("%s(): Initialize x or y failed!\n", __func__);
            break;
        }

        if(EC_POINT_get_affine_coordinates(pGroup, pPublicPT, x, y, new_ctx) <= 0) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        tSM2State.dwPublicSize = (EC_GROUP_order_bits(EC_KEY_get0_group(pECKey))+7)/8;
        tSM2State.pbyPublicX = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        tSM2State.pbyPublicY = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        BN_bn2bin(x, tSM2State.pbyPublicX);
        BN_bn2bin(y, tSM2State.pbyPublicY);

        if ((pEcdsaSig = d2i_ECDSA_SIG(NULL, &sig, (long)siglen)) == NULL) {
            printf("%s(): d2i_ECDSA_SIG failed\n", __func__);
            break;
        }

        ECDSA_SIG_get0(pEcdsaSig, &pr, &ps);
        tSM2State.pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        tSM2State.pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        tSM2State.dwSignatureRSize = BN_bn2bin(pr, tSM2State.pbySignatureR);
        tSM2State.dwSignatureSSize = BN_bn2bin(ps, tSM2State.pbySignatureS);
        tSM2State.pbyMessageData = sfzutf_discard_const(tbs);
        tSM2State.dwMessageSize = tbslen;
        tSM2State.pbyUserIdentity = sfzutf_discard_const(ECurve_SM2_Fp256_UserIdentity);
        tSM2State.dwUserIdentityLen = sizeof(ECurve_SM2_Fp256_UserIdentity);

        if((ret = VMF_SM2_Do_Verify(ptHandle, &tSM2State)) != 0) {
            if(ret == -18) {
                printf("%s(): SM2 verify failed\n", __func__);
            } else {
                printf("%s(): An error occured when doing SM2 verify.\n", __func__);
            }
            break;
        }

        ret = 1;
    }while (0);

    ECDSA_SIG_free(pEcdsaSig);

    if(tSM2State.pbyPublicX || tSM2State.pbyPublicY) {
        if(tSM2State.pbyPublicX){
            free(tSM2State.pbyPublicX);
            tSM2State.pbyPublicX = NULL;
        }
        if(tSM2State.pbyPublicY) {
            free(tSM2State.pbyPublicY);
            tSM2State.pbyPublicY = NULL;
        }
        tSM2State.dwPublicSize = 0;
    }

    if(tSM2State.pbySignatureR) {
        free(tSM2State.pbySignatureR);
        tSM2State.pbySignatureR = NULL;
        tSM2State.dwSignatureRSize = 0;
    }

    if(tSM2State.pbySignatureS) {
        free(tSM2State.pbySignatureS);
        tSM2State.pbySignatureS = NULL;
        tSM2State.dwSignatureSSize = 0;
    }

    BN_CTX_end(new_ctx);
    BN_CTX_free(new_ctx);

    return ret;
}

static int Secretskin_sm2_encrypt(EVP_PKEY_CTX *ctx, unsigned char *out, size_t *outlen, const unsigned char *in, size_t inlen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const EC_GROUP *pGroup = NULL;
    const EC_POINT *pPublicPT = NULL;
    BN_CTX *new_ctx = NULL;
    BIGNUM *x = NULL, *y = NULL;
    int ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if( (ctx == NULL) ||
            (outlen == NULL) ||
            (in == NULL) || (inlen == 0)) {
            printf("%s(): Input error!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        ptHandle = ptSM2Info->ptHandle;

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        if(out == NULL && outlen != NULL) {
            *outlen = 2 * ((EC_GROUP_order_bits(pGroup)+7)/8) + 32 + inlen;
            return 1;
        }

        pPublicPT = EC_KEY_get0_public_key(pECKey);

        new_ctx = BN_CTX_new();
        BN_CTX_start(new_ctx);
        x = BN_CTX_get(new_ctx);
        y = BN_CTX_get(new_ctx);
        if (x == NULL || y == NULL) {
            printf("%s(): Initialize x or y failed!\n", __func__);
            break;
        }

        if(EC_POINT_get_affine_coordinates(pGroup, pPublicPT, x, y, new_ctx) <= 0) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        tSM2State.dwPublicSize = (EC_GROUP_order_bits(EC_KEY_get0_group(pECKey))+7)/8;
        tSM2State.pbyPublicX = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        tSM2State.pbyPublicY = (unsigned char *)calloc(1, tSM2State.dwPublicSize);
        BN_bn2bin(x, tSM2State.pbyPublicX);
        BN_bn2bin(y, tSM2State.pbyPublicY);
        tSM2State.pbyMessageData = sfzutf_discard_const(in);
        tSM2State.dwMessageSize = inlen;
        tSM2State.pbyWrappedData = out;
        tSM2State.dwWrappedDataBytes = *outlen;
        if( 0 != VMF_SM2_Wrap(ptHandle, &tSM2State) ) {
            printf("%s(): VMF_SM2_Wrap fail!\n", __func__);
            break;
        }

        ret = 1;
    }while (0);

    // x & y is obtained from CTX by BN_CTX_get() , and they should be freed by BN_CTX_free().
    // BN_clear_free(x);
    // BN_clear_free(y);
    BN_CTX_end(new_ctx);
    BN_CTX_free(new_ctx);
    return ret;
}

static int SecretSkin_sm2_decrypt(EVP_PKEY_CTX *ctx, unsigned char *out, size_t *outlen, const unsigned char *in, size_t inlen)
{
    VMF_SM2_STATE_T tSM2State;
    TSM2Info *ptSM2Info = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    EC_KEY *pECKey = NULL;
    const EC_GROUP *pGroup = NULL;
    const BIGNUM *pPrivateBN = NULL;
    int iPlainTextSize = 0;
    int ret = 0;

    memset(&tSM2State, 0, sizeof(VMF_SM2_STATE_T));

    do {
        if( (ctx == NULL) ||
            (outlen == NULL) ||
            (in == NULL) || (inlen == 0)) {
            printf("%s(): Input error!\n", __func__);
            return 0;
        }

        if((ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        ptHandle = ptSM2Info->ptHandle;

        if((pECKey = (EC_KEY*)EVP_PKEY_get0(pKey)) == NULL) {
            printf("%s(): Getting EC_KEY from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if((pGroup = EC_KEY_get0_group(pECKey)) == NULL) {
            printf("%s(): Getting EC_GROUP from EC_KEY failed!\n", __func__);
            return 0;
        }

        if(out == NULL && outlen != NULL) {
            iPlainTextSize = inlen - 32 - 2 * ((EC_GROUP_order_bits(pGroup)+7)/8);
            if(iPlainTextSize <= 0) {
                printf("%s(): Input size NOT matched cipher text size!\n", __func__);
                return 0;
            }
            *outlen = (size_t)iPlainTextSize;
            return 1;
        }

        pPrivateBN =  EC_KEY_get0_private_key(pECKey);

        tSM2State.dwPrivateDataSize = BN_num_bytes(pPrivateBN);
        tSM2State.pbyPrivateData = (unsigned char*)calloc(1, tSM2State.dwPrivateDataSize);

        if (tSM2State.pbyPrivateData == NULL) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(pPrivateBN, tSM2State.pbyPrivateData);
        tSM2State.pbyMessageData = out;
        tSM2State.dwMessageSize = *outlen;
        tSM2State.pbyWrappedData = sfzutf_discard_const(in);
        tSM2State.dwWrappedDataBytes = inlen;

        if( 0 != VMF_SM2_Unwrap(ptHandle, &tSM2State) ) {
            printf("%s(): VMF_SM2_Unwrap fail.\n", __func__);
            break;
        }

        ret = 1;
    }while (0);

    if(tSM2State.pbyPrivateData) {
        free(tSM2State.pbyPrivateData);
        tSM2State.pbyPrivateData = NULL;
    }

    return ret;
}

static int SecretSkin_sm2_ctrl(EVP_PKEY_CTX *ctx, int type, int p1, void *p2)
{
    (void)ctx;
    (void)type;
    (void)p1;
    (void)p2;

    return 1;
}

static void SecretSkin_sm2_cleanup(EVP_PKEY_CTX *ctx)
{
    TSM2Info *ptSM2Info = (TSM2Info *)EVP_PKEY_CTX_get_data(ctx);

    if(ptSM2Info != NULL) {
        VMF_SM2_Release(ptSM2Info->ptHandle);
        free(ptSM2Info);
        EVP_PKEY_CTX_set_data(ctx, NULL);
    }
}

EVP_PKEY_METHOD* SecretSkin_load_sm2_md()
{
    if(SecretSkin_sm2_md == NULL) {
        SecretSkin_sm2_md = EVP_PKEY_meth_new(EVP_PKEY_SM2, 0);
    }
    return Loading_SecretSkin_sm2_md();
}

void SecretSkin_free_sm2_md()
{
    EVP_PKEY_meth_free(SecretSkin_sm2_md);
}

EVP_PKEY_METHOD* Loading_SecretSkin_sm2_md()
{
    EVP_PKEY_meth_set_init(SecretSkin_sm2_md, SecretSkin_sm2_init);
    EVP_PKEY_meth_set_copy(SecretSkin_sm2_md, SecretSkin_sm2_copy);
    EVP_PKEY_meth_set_keygen(SecretSkin_sm2_md, NULL, SecretSkin_sm2_generate_key);
    EVP_PKEY_meth_set_derive(SecretSkin_sm2_md, NULL, SecretSkin_sm2_compute_key);
    EVP_PKEY_meth_set_sign(SecretSkin_sm2_md, NULL, SecretSkin_sm2_sign);
    EVP_PKEY_meth_set_verify(SecretSkin_sm2_md, NULL, SecretSkin_sm2_verify);
    EVP_PKEY_meth_set_digestsign(SecretSkin_sm2_md, SecretSkin_sm2_do_sign);
    EVP_PKEY_meth_set_digestverify(SecretSkin_sm2_md, SecretSkin_sm2_do_verify);
    EVP_PKEY_meth_set_encrypt(SecretSkin_sm2_md, NULL, Secretskin_sm2_encrypt);
    EVP_PKEY_meth_set_decrypt(SecretSkin_sm2_md, NULL, SecretSkin_sm2_decrypt);
    EVP_PKEY_meth_set_ctrl(SecretSkin_sm2_md, SecretSkin_sm2_ctrl, NULL);
    EVP_PKEY_meth_set_cleanup(SecretSkin_sm2_md, SecretSkin_sm2_cleanup);

    return SecretSkin_sm2_md;
}
#endif
