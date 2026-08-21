#include <string.h>
#include "SecretSkin_Ec.h"

EC_KEY_METHOD *SecretSkin_ec_key_md = NULL;
EVP_PKEY_METHOD *SecretSkin_eddsa_ed25519_md = NULL;
EVP_PKEY_METHOD *SecretSkin_x25519_md = NULL;

#ifndef OPENSSL_NO_EC
int SecretSkin_ec_init(EC_KEY *key)
{
    TECInfo *ptECInfo = NULL, *ptECInfoNew = NULL;
    unsigned int *pPrivKeyBlob = NULL, *pPrivKeyBlobNew = NULL;
    unsigned int *pECDH = NULL;
    unsigned int *pSm2Mode = NULL;
    int ok = 0;

    if(key == NULL) {
        printf("[%s:%u] EC_KEY is NULL.\n", __func__, __LINE__);
        return 0;
    }

    do {
        if( (ptECInfo = (TECInfo*)EC_KEY_get_ex_data(key, 0) ) == NULL ) {
            ptECInfoNew = (TECInfo *)calloc(1, sizeof(TECInfo));
            if ( unlikely(NULL == ptECInfoNew) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }
            EC_KEY_set_ex_data(key, 0, ptECInfoNew);
        }
        if( (pPrivKeyBlob = (unsigned int*)EC_KEY_get_ex_data(key, 1) ) == NULL ) {
            pPrivKeyBlobNew = (unsigned int *)calloc(1, sizeof(unsigned int));
            if ( unlikely(NULL == pPrivKeyBlobNew) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }
            EC_KEY_set_ex_data(key, 1, pPrivKeyBlobNew);
        }
        if( (pECDH = (unsigned int*)EC_KEY_get_ex_data(key, 2) ) == NULL ) {
            pECDH = (unsigned int *)calloc(1, sizeof(unsigned int));
            if ( unlikely(NULL == pECDH) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }
            EC_KEY_set_ex_data(key, 2, pECDH);
        }
        if( (pSm2Mode = (unsigned int*)EC_KEY_get_ex_data(key, 3) ) == NULL ) {
            pSm2Mode = (unsigned int *)calloc(1, sizeof(unsigned int));
            if ( unlikely(NULL == pSm2Mode) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }
            EC_KEY_set_ex_data(key, 3, pSm2Mode);
        }
        ok = 1;
    }while (0);

    if (ok != 1) {
        if (ptECInfoNew != ptECInfo) {
            EC_KEY_set_ex_data(key, 0, ptECInfo);
            free(ptECInfoNew);
        }

        // pPrivKeyBlob & pPrivKeyBlobNew must be NULL if execution reaches here.
        // pECDH must be NULL if execution reaches here.
        EC_KEY_set_ex_data(key, 2, NULL);

        EC_KEY_set_ex_data(key, 3, NULL);
    }

    return ok;
}

int SecretSkin_ec_keygen(EC_KEY *key)
{
#if 1
    int ok = 0;
    BIGNUM *priv_key = NULL;
    BIGNUM *x = NULL;
    BIGNUM *y = NULL;
    TECInfo*    ptECInfo = NULL;
    unsigned int *pIsEcdh = NULL;
    unsigned int *pSm2Mode = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    const EC_GROUP *pGroup = NULL;
    EC_POINT *pECPointPubKey = NULL;

    do {
        if( unlikely( (key == NULL) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pIsEcdh = EC_KEY_get_ex_data(key, 2)) == NULL) ||
                        ((pSm2Mode = EC_KEY_get_ex_data(key, 3)) == NULL))) {
            printf("[%s:%u] EC_KEY_get_ex_data fail.\n", __func__, __LINE__);
            break;
        }

        ptECState = &ptECInfo->tECState;

        if (ptECState->pbyPrivateData) {
            free(ptECState->pbyPrivateData);
            ptECState->pbyPrivateData = NULL;
            ptECState->dwPrivateDataSize = 0;
        }
        if (ptECState->pbyPublicEccX) {
            free(ptECState->pbyPublicEccX);
            ptECState->pbyPublicEccX = NULL;
            ptECState->dwPublicEccSize = 0;
        }
        if (ptECState->pbyPublicEccY) {
            free(ptECState->pbyPublicEccY);
            ptECState->pbyPublicEccY = NULL;
            ptECState->dwPublicEccSize = 0;
        }

        ptECState->dwPublicEccSize = (EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        ptECState->pbyPublicEccX = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);
        ptECState->pbyPublicEccY = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);

        ptECState->bCheckKeyPair = 1;

        ptECState->bIsEcdhKey = *pIsEcdh;

        ptECState->iSm2Mode = *pSm2Mode;

        if ( 0 != VMF_ECDSA_GenKeyPair(ptECInfo->ptHandle, ptECState) ) {
            break;
        }

        priv_key = BN_new();
        x = BN_new();
        y = BN_new();

        BN_bin2bn(ptECState->pbyPrivateKeyBlobData, ptECState->dwPrivateKeyBlobSize, priv_key);
#if 0
        printf("\n%s::%d -----BEGIN EC PRIVATE KEY-----\n", __func__, __LINE__);
        BN_print_fp(stdout, priv_key);
        printf("\n%s::%d -----END EC PRIVATE KEY-----\n", __func__, __LINE__);
#endif
        ok = EC_KEY_set_private_key(key, priv_key);
        if (!ok) {
            printf("[%s:%u] EC_KEY_set_private_key failed\n", __func__, __LINE__);
            break;
        }
        BN_bin2bn(ptECState->pbyPublicEccX, ptECState->dwPublicEccSize, x);
        BN_bin2bn(ptECState->pbyPublicEccY, ptECState->dwPublicEccSize, y);
#if 0
        printf("\n%s::%d -----BEGIN EC PUBLIC KEY ECC X-----\n", __func__, __LINE__);
        BN_print_fp(stdout, x);
        printf("\n%s::%d -----END EC PUBLIC KEY ECC X-----\n", __func__, __LINE__);

        printf("\n%s::%d -----BEGIN EC PUBLIC KEY ECC Y-----\n", __func__, __LINE__);
        BN_print_fp(stdout, y);
        printf("\n%s::%d -----END EC PUBLIC KEY ECC Y-----\n", __func__, __LINE__);
#endif
        pGroup = EC_KEY_get0_group(key);
        if (!pGroup) {
            printf("[%s:%u] EC_KEY_get0_group == NULL.\n", __func__, __LINE__);
            break;
        }

        pECPointPubKey = EC_POINT_new(pGroup);

        if (!EC_POINT_set_affine_coordinates(pGroup, pECPointPubKey, x, y, NULL)) {
            printf("[%s:%u] EC_POINT_set_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }
        ok = EC_KEY_set_public_key(key, pECPointPubKey);
        if (!ok) {
            printf("[%s:%u] EC_KEY_set_public_key failed\n", __func__, __LINE__);
        }
    }while (0);
    
    EC_POINT_free(pECPointPubKey);
    BN_free(y);
    BN_free(x);
    BN_free(priv_key);
    
    return ok;
#else
    // reference code from openssl sw engine

    int ok = 0;
    BN_CTX *ctx = NULL;
    BIGNUM *priv_key = NULL;
    const BIGNUM *order = NULL;
    EC_POINT *pub_key = NULL;

    if ((ctx = BN_CTX_new()) == NULL)
        goto err;

    if (key->priv_key == NULL) {
        priv_key = BN_new();
        if (priv_key == NULL)
            goto err;
    } else
        priv_key = key->priv_key;

    order = EC_GROUP_get0_order(key->group);
    if (order == NULL)
        goto err;

    do
        if (!BN_priv_rand_range(priv_key, order))
            goto err;
    while (BN_is_zero(priv_key)) ;

    if (key->pub_key == NULL) {
        pub_key = EC_POINT_new(key->group);
        if (pub_key == NULL)
            goto err;
    } else
        pub_key = key->pub_key;

    if (!EC_POINT_mul(key->group, pub_key, priv_key, NULL, NULL, ctx))
        goto err;

    key->priv_key = priv_key;
    key->pub_key = pub_key;

    ok = 1;

err:
    if (key->pub_key == NULL)
        EC_POINT_free(pub_key);
    if (key->priv_key != priv_key)
        BN_free(priv_key);
    BN_CTX_free(ctx);
    return ok;
#endif
}

int SecretSkin_ecdh_compute_key(unsigned char **pout, size_t *poutlen, const EC_POINT *pub_key, const EC_KEY *key)
{
    int ret = 0;
    TECInfo*    ptECInfo = NULL;
    unsigned int *pIsEcdh = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    const EC_GROUP *pGroup = NULL;
    const BIGNUM *pPrivateBN = NULL;
    BN_CTX *ctx;
    BIGNUM *pOx = NULL, *pOy = NULL;
    unsigned char *pOutPubX = NULL, *pOutPubY = NULL;
    unsigned int dwPubLenX = 0, dwPubLenY = 0;
    unsigned int ctx_started = 0;

    if((ctx = BN_CTX_new()) == NULL) {
        printf("[%s:%u] BN_CTX_new failed.\n", __func__, __LINE__);
        return 0;
    }

    do {
        if( unlikely( (key == NULL) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pIsEcdh = EC_KEY_get_ex_data(key, 2)) == NULL))) {
            printf("[%s:%u] EC_KEY_get_ex_data fail.\n", __func__, __LINE__);
            break;
        }

        pGroup = EC_KEY_get0_group(key);
        if(!pGroup) {
            printf("[%s:%u] EC_KEY_get0_group == NULL.\n", __func__, __LINE__);
            break;
        }

        ptECState = &ptECInfo->tECState;

        if (ptECState->pbyPrivateKeyBlobData) {
            free(ptECState->pbyPrivateKeyBlobData);
            ptECState->pbyPrivateKeyBlobData = NULL;
            ptECState->dwPrivateKeyBlobSize = 0;
        }
        if (ptECState->pbyPrivateData) {
            free(ptECState->pbyPrivateData);
            ptECState->pbyPrivateData = NULL;
            ptECState->dwPrivateDataSize = 0;
        }
        if (ptECState->pbyPublicEccX) {
            free(ptECState->pbyPublicEccX);
            ptECState->pbyPublicEccX = NULL;
            ptECState->dwPublicEccSize = 0;
        }
        if (ptECState->pbyPublicEccY) {
            free(ptECState->pbyPublicEccY);
            ptECState->pbyPublicEccY = NULL;
            ptECState->dwPublicEccSize = 0;
        }

        ptECState->dwPublicEccSize = (EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        ptECState->pbyPublicEccX = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);
        ptECState->pbyPublicEccY = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);

        pPrivateBN = EC_KEY_get0_private_key(key);
        if(pPrivateBN == NULL) {
            printf("%s(): Cannot get private key!\n", __func__);
            break;
        }

        ptECState->bUsingPrivateKeyBlob = 1;
        ptECState->dwPrivateKeyBlobSize = (unsigned int)BN_num_bytes(pPrivateBN);
        ptECState->pbyPrivateKeyBlobData = (unsigned char*)calloc(1, ptECState->dwPrivateKeyBlobSize);
        if (ptECState->pbyPrivateKeyBlobData == NULL) {
            printf("%s():out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(pPrivateBN, ptECState->pbyPrivateKeyBlobData);

        BN_CTX_start(ctx);
        ctx_started = 1;
        pOx = BN_CTX_get(ctx);
        pOy = BN_CTX_get(ctx);

        //Retrive the pub_key (from outside)
        if (!EC_POINT_get_affine_coordinates(pGroup, pub_key, pOx, pOy, ctx)) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }

        if(BN_num_bytes(pOx) != BN_num_bytes(pOy)) {
            printf("%s(): Outside public key X NOT equal to outside public key Y!\n", __func__);
            break;
        }

        pOutPubX = (unsigned char*)calloc(1, BN_num_bytes(pOx));
        pOutPubY = (unsigned char*)calloc(1, BN_num_bytes(pOy));

        dwPubLenX = BN_bn2bin(pOx, pOutPubX);
        dwPubLenY = BN_bn2bin(pOy, pOutPubY);

        if(dwPubLenX != dwPubLenY) {
            printf("%s(): Public key (from outside) X NOT equal to public key (from outside) Y!\n", __func__);
            break;
        }

        if ( 0 != VMF_ECDH_Compute_Key(ptECInfo->ptHandle, ptECState, pOutPubX, pOutPubY, dwPubLenX) ) {
            printf("[%s:%u] VMF_ECDH_Compute_Key failed.\n", __func__, __LINE__);
            break;
        }

        *poutlen = ptECState->dwSharedSecretSize;
        *pout = ptECState->pbySharedSecret;
        // No need to free ptECState->pbySharedSecret because it is freed in ECDH_compute_key

        ret = 1;
    } while(0);

    if(pOutPubX) {
        free(pOutPubX);
        pOutPubX = NULL;
    }

    if(pOutPubY) {
        free(pOutPubY);
        pOutPubY = NULL;
    }

    if (ctx_started) {
        ctx_started = 0;
        BN_CTX_end(ctx);
    }
    BN_CTX_free(ctx);

    return (ret == 1 ? ptECState->dwSharedSecretSize : 0);
}

int SecretSkin_ec_compute_key(unsigned char **pout, size_t *poutlen, const EC_POINT *pub_key, const EC_KEY *key)
{
    int ok = 0;
    TECInfo*    ptECInfo = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    BIGNUM *x = NULL;
    BIGNUM *y = NULL;
    const EC_GROUP *pGroup = NULL;
    unsigned char *buf = NULL;
    size_t buflen = 0, len = 0;

    do {
        if( unlikely( (key == NULL) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ) ) {
            printf("[%s:%u] EC_KEY_get_ex_data fail.\n", __func__, __LINE__);
            break;
        }

        pGroup = EC_KEY_get0_group(key);
        if(!pGroup) {
            printf("[%s:%u] EC_KEY_get0_group == NULL.\n", __func__, __LINE__);
            break;
        }

        ptECState = &ptECInfo->tECState;

        if (ptECInfo->tECState.pbyPublicEccX) {
            free(ptECInfo->tECState.pbyPublicEccX);
            ptECInfo->tECState.pbyPublicEccX = NULL;
            ptECInfo->tECState.dwPublicEccSize = 0;
        }
        if (ptECInfo->tECState.pbyPublicEccY) {
            free(ptECInfo->tECState.pbyPublicEccY);
            ptECInfo->tECState.pbyPublicEccY = NULL;
            ptECInfo->tECState.dwPublicEccSize = 0;
        }

        ptECState->dwPublicEccSize = (EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        ptECState->pbyPublicEccX = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);
        ptECState->pbyPublicEccY = (unsigned char*)calloc(1, ptECState->dwPublicEccSize);

        ptECState->bCheckKeyPair = 1;

        if ( 0 != VMF_EC_GenPubKey(ptECInfo->ptHandle, ptECState) ) {
            break;
        }

        x = BN_new();
        y = BN_new();

        BN_bin2bn(ptECState->pbyPublicEccX, ptECState->dwPublicEccSize, x);
        BN_bin2bn(ptECState->pbyPublicEccY, ptECState->dwPublicEccSize, y);

        EC_POINT_set_affine_coordinates(pGroup, sfzutf_discard_const(pub_key), x, y, NULL);

        buflen = (EC_GROUP_get_degree(pGroup)+7)/8;

        len = BN_num_bytes(x);
        if (len > buflen) {
            printf("[%s:%u] len(%zu) > poutlen(%zu).\n", __func__, __LINE__, len, *poutlen);
            break;
        }

        if ((buf = OPENSSL_malloc(buflen)) == NULL) {
            printf("[%s:%u] OPENSSL_malloc failed.\n", __func__, __LINE__);
            break;
        }

        memset(buf, 0, buflen);
        if (len != (size_t)BN_bn2bin(x, buf)) {
            printf("%s(): BN_bn2bin failed.\n", __func__);
            OPENSSL_free(buf);
            buflen = 0;
            buf = NULL;
            break;
        }

        ok = 1;
    }while (0);

    BN_free(y);
    BN_free(x);

    if(buf) {
        free(buf);
        buf = NULL;
    }
    
    if (ptECState) {
        free(ptECState->pbyPublicEccY);
        free(ptECState->pbyPublicEccX);
        ptECState->pbyPublicEccY = ptECState->pbyPublicEccX = NULL;
        ptECState->dwPublicEccSize = 0;
    }
    
    if (pout && poutlen) {
        *pout = buf;
        *poutlen = buflen;
    }

    return ok;
#if 0
    // reference code from openssl sw engine

    BN_CTX *ctx;
    EC_POINT *tmp = NULL;
    BIGNUM *x = NULL;
    const BIGNUM *priv_key;
    const EC_GROUP *group;
    int ret = 0;
    size_t buflen, len;
    unsigned char *buf = NULL;

    if ((ctx = BN_CTX_new()) == NULL)
        goto err;
    BN_CTX_start(ctx);
    x = BN_CTX_get(ctx);
    if (x == NULL) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_MALLOC_FAILURE);
        goto err;
    }

    priv_key = EC_KEY_get0_private_key(ecdh);
    if (priv_key == NULL) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, EC_R_MISSING_PRIVATE_KEY);
        goto err;
    }

    group = EC_KEY_get0_group(ecdh);

    if (EC_KEY_get_flags(ecdh) & EC_FLAG_COFACTOR_ECDH) {
        if (!EC_GROUP_get_cofactor(group, x, NULL) ||
            !BN_mul(x, x, priv_key, ctx)) {
            ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_MALLOC_FAILURE);
            goto err;
        }
        priv_key = x;
    }

    if ((tmp = EC_POINT_new(group)) == NULL) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_MALLOC_FAILURE);
        goto err;
    }

    if (!EC_POINT_mul(group, tmp, NULL, pub_key, priv_key, ctx)) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, EC_R_POINT_ARITHMETIC_FAILURE);
        goto err;
    }

    if (!EC_POINT_get_affine_coordinates(group, tmp, x, NULL, ctx)) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, EC_R_POINT_ARITHMETIC_FAILURE);
        goto err;
    }

    buflen = (EC_GROUP_get_degree(group) + 7) / 8;
    len = BN_num_bytes(x);
    if (len > buflen) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_INTERNAL_ERROR);
        goto err;
    }
    if ((buf = OPENSSL_malloc(buflen)) == NULL) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_MALLOC_FAILURE);
        goto err;
    }

    memset(buf, 0, buflen - len);
    if (len != (size_t)BN_bn2bin(x, buf + buflen - len)) {
        ECerr(EC_F_ECDH_SIMPLE_COMPUTE_KEY, ERR_R_BN_LIB);
        goto err;
    }

    *pout = buf;
    *poutlen = buflen;
    buf = NULL;

    ret = 1;

err:
    EC_POINT_clear_free(tmp);
    BN_CTX_end(ctx);
    BN_CTX_free(ctx);
    OPENSSL_free(buf);
    return ret;
#endif
}

int SecretSkin_ec_sign(int type, const unsigned char *dgst, int dlen, unsigned char *sig, unsigned int *siglen,
                       const BIGNUM *kinv, const BIGNUM *r, EC_KEY *key)
{
    (void)kinv;
    (void)r;
    const BIGNUM *pPrivateBN = NULL;
    TECInfo*    ptECInfo = NULL;
    unsigned int *pPrivKeyBlob = NULL;
    VMF_EC_HANDLE_T* ptHandle = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    ECDSA_SIG *s = ECDSA_SIG_new();
    const BIGNUM *pr = NULL, *ps = NULL;
    int ok = 0;

    do {
        if( unlikely( (key == NULL) || (sig == NULL) ||
                        (dgst == NULL) || (dlen <= 0) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pPrivKeyBlob = EC_KEY_get_ex_data(key, 1)) == NULL) ) ) {
            printf("[%s:%u] Inputs error!\n", __func__, __LINE__);
            break;
        }

        ptHandle = ptECInfo->ptHandle;
        ptECState = &ptECInfo->tECState;
        printf("%s():*pPrivKeyBlob = %u\n", __func__, *pPrivKeyBlob);


        pPrivateBN = EC_KEY_get0_private_key(key);
        if(pPrivateBN == NULL) {
            printf("%s(): Cannot get private key!\n", __func__);
            break;
        }

        if(*pPrivKeyBlob == 1) {
            ptECState->bUsingPrivateKeyBlob = 1;
            ptECState->dwPrivateKeyBlobSize = (unsigned int)BN_num_bytes(pPrivateBN);
            ptECState->pbyPrivateKeyBlobData = (unsigned char*)calloc(1, ptECState->dwPrivateKeyBlobSize);

            if (unlikely ( (ptECState->pbyPrivateKeyBlobData == NULL) || (s == NULL) ) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            BN_bn2bin(pPrivateBN, ptECState->pbyPrivateKeyBlobData);
        } else {
#if 0
            printf("\n%s::%d -----BEGIN EC PRIVATE KEY-----\n", __func__, __LINE__);
            BN_print_fp(stdout, pPrivateBN);
            printf("\n%s::%d -----END EC PRIVATE KEY-----\n", __func__, __LINE__);
#endif
            ptECState->bUsingPrivateKeyBlob = 0;
            ptECState->dwPrivateDataSize = (unsigned int)BN_num_bytes(pPrivateBN);
            ptECState->pbyPrivateData = (unsigned char*)calloc(1, ptECState->dwPrivateDataSize);
            if (unlikely ( (ptECState->pbyPrivateData == NULL) || (s == NULL) ) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            BN_bn2bin(pPrivateBN, ptECState->pbyPrivateData);
        }


        ptECState->pbyMessageData = sfzutf_discard_const(dgst);
        ptECState->dwMessageSize = (unsigned int)dlen;

        switch(type) {
            case NID_sha1:
                ptECState->dwHashBits = 160;
                break;
            case NID_sha224:
                ptECState->dwHashBits = 224;
                break;
            case NID_sha256:
                ptECState->dwHashBits = 256;
                break;
            case NID_sha384:
                ptECState->dwHashBits = 384;
                break;
            case NID_sha512:
                ptECState->dwHashBits = 512;
                break;
            default:
                ptECState->dwHashBits = 0;
                break;
        }

        if( 0 != VMF_ECDSA_Sign(ptHandle, &ptECInfo->tECState) ) {
            printf("%s():VMF_DSA_Do_Sign failed\n", __func__);
            break;
        }

        if(!ECDSA_SIG_set0(s,
                           BN_bin2bn(ptECState->pbySignatureR,
                                     ptECState->dwSignatureRSize,
                                     NULL),
                           BN_bin2bn(ptECState->pbySignatureS,
                                     ptECState->dwSignatureSSize,
                                     NULL)) ) {
            printf("[%s:%u] ECDSA_SIG_set0 fail\n", __func__, __LINE__);
            break;
        }

        pr = ECDSA_SIG_get0_r(s);
        ps = ECDSA_SIG_get0_s(s);

        if (unlikely (pr == NULL || ps == NULL) ) {
            printf("[%s:%u] Initialize ret->r or ret->s failed.\n", __func__, __LINE__);
            break;
        }
        *siglen = i2d_ECDSA_SIG(s, &sig);
        ok = 1;
    } while (0);

    if (ptECState) {
        if (ptECState->pbySignatureR) {
            free(ptECState->pbySignatureR);
            ptECState->pbySignatureR = NULL;
            ptECState->dwSignatureRSize = 0;
        }
        if (ptECState->pbySignatureS) {
            free(ptECState->pbySignatureS);
            ptECState->pbySignatureS = NULL;
            ptECState->dwSignatureRSize = 0;
        }
    }
    ECDSA_SIG_free(s);

    return ok;
}

ECDSA_SIG * SecretSkin_ec_do_sign(const unsigned char *dgst, int dgst_len, const BIGNUM *in_kinv, const BIGNUM *in_r, EC_KEY *key)
{
    (void)in_kinv;
    (void)in_r;
    const BIGNUM *pPrivateBN = NULL;
    TECInfo*    ptECInfo = NULL;
    unsigned int *pPrivKeyBlob = NULL;
    VMF_EC_HANDLE_T* ptHandle = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    ECDSA_SIG *ret = ECDSA_SIG_new();
    int ok = 0;

    do {
        if( unlikely( (key == NULL) || (dgst == NULL) || (dgst_len <= 0) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pPrivKeyBlob = EC_KEY_get_ex_data(key, 1)) == NULL) )) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        ptHandle = ptECInfo->ptHandle;
        ptECState = &ptECInfo->tECState;

        pPrivateBN = EC_KEY_get0_private_key(key);
        if(pPrivateBN == NULL) {
            printf("%s(): Cannot get private key!\n", __func__);
            break;
        }

        if(*pPrivKeyBlob == 1) {
            ptECState->bUsingPrivateKeyBlob = 1;
            ptECState->dwPrivateKeyBlobSize = (unsigned int)BN_num_bytes(pPrivateBN);
            ptECState->pbyPrivateKeyBlobData = (unsigned char*)calloc(1, ptECState->dwPrivateKeyBlobSize);

            if (unlikely ( (ptECState->pbyPrivateKeyBlobData == NULL) || (ret == NULL) ) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            BN_bn2bin(pPrivateBN, ptECState->pbyPrivateKeyBlobData);
        } else {
            ptECState->bUsingPrivateKeyBlob = 0;
            ptECState->dwPrivateDataSize = (unsigned int)BN_num_bytes(pPrivateBN);
            ptECState->pbyPrivateData = (unsigned char*)calloc(1, ptECState->dwPrivateDataSize);
            if (unlikely ( (ptECState->pbyPrivateData == NULL) || (ret == NULL) ) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            BN_bn2bin(pPrivateBN, ptECState->pbyPrivateData);
        }

        ptECState->pbyMessageData = sfzutf_discard_const(dgst);
        ptECState->dwMessageSize = (unsigned int)dgst_len;
        if( 0 != VMF_ECDSA_Do_Sign(ptHandle, &ptECInfo->tECState) ) {
            printf("VMF_DSA_Do_Sign failed\n");
            break;
        }

        if(!ECDSA_SIG_set0(ret,
                           BN_bin2bn(ptECState->pbySignatureR, 
                                     ptECState->dwSignatureRSize, 
                                     NULL),
                           BN_bin2bn(ptECState->pbySignatureS, 
                                     ptECState->dwSignatureSSize, 
                                     NULL)) ) {
            printf("[%s:%u] ECDSA_SIG_set0 fail\n", __func__, __LINE__);
            break;
        }

        ok = 1;
    }while (0);

    if (!ok) {
        // *pr & *ps will be freed in ECDSA_SIG_free().
        ECDSA_SIG_free(ret);
        ret = NULL;
    }

    if (ptECState) {
        if (ptECState->pbySignatureR) {
            free(ptECState->pbySignatureR);
            ptECState->pbySignatureR = NULL;
            ptECState->dwSignatureRSize = 0;
        }
        if (ptECState->pbySignatureS) {
            free(ptECState->pbySignatureS);
            ptECState->pbySignatureS = NULL;
            ptECState->dwSignatureRSize = 0;
        }
    }
    return ret;
}

int SecretSkin_ec_verify(int type, const unsigned char *dgst, int dgst_len, const unsigned char *sigbuf, int sig_len, EC_KEY *key)
{
    TECInfo*    ptECInfo = NULL;
    unsigned int *pPrivKeyBlob = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    ECDSA_SIG *sig = NULL;
    const EC_GROUP *group = NULL;
    const EC_POINT *pub_key = NULL;
    const BIGNUM *pr = NULL, *ps = NULL;
    BIGNUM *px = NULL, *py = NULL;
    unsigned char* pPublicKey = NULL;
    BN_CTX *ctx = BN_CTX_new();
    unsigned int dwPubLenX = 0, dwPubLenY = 0;
    unsigned int ctx_started = 0;
    int ok = 0;

    do {
        if ( unlikely( (dgst == NULL) || (dgst_len <= 0) ||
                        (sigbuf == NULL) || (sig_len <= 0) ||
                        (key == NULL) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pPrivKeyBlob = EC_KEY_get_ex_data(key, 1)) == NULL)) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        if ((sig = d2i_ECDSA_SIG(NULL, &sigbuf, (long)sig_len)) == NULL) {
            printf("%s(): d2i_ECDSA_SIG failed!\n", __func__);
            break;
        }

        ptHandle = ptECInfo->ptHandle;
        ptECState = &ptECInfo->tECState;
        printf("%s():*pPrivKeyBlob = %u\n", __func__, *pPrivKeyBlob);

        pub_key = EC_KEY_get0_public_key(key);
        if(pub_key == NULL) {
            printf("%s(): Cannot get public key!\n", __func__);
            break;
        }

        group = EC_KEY_get0_group(key);
        if(group == NULL) {
            printf("%s(): Cannot get group!\n", __func__);
            break;
        }

        BN_CTX_start(ctx);
        ctx_started = 1;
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
        //printf("BN_num_bytes(px)= %u, BN_num_bytes(py) = %u\n", BN_num_bytes(px), BN_num_bytes(py));

        ptECState->pbyPublicEccX = (unsigned char*)calloc(1, BN_num_bytes(px));
        ptECState->pbyPublicEccY = (unsigned char*)calloc(1, BN_num_bytes(py));

        dwPubLenX = BN_bn2bin(px, ptECState->pbyPublicEccX);
        dwPubLenY = BN_bn2bin(py, ptECState->pbyPublicEccY);

        if(dwPubLenX != dwPubLenY) {
            printf("%s(): Public key X NOT equal to public key Y!\n", __func__);
            break;
        }

        ptECState->dwPublicEccSize = dwPubLenX;
        ptECState->pbyMessageData = sfzutf_discard_const(dgst);
        ptECState->dwMessageSize = (unsigned int)dgst_len;

        EC_POINT_point2buf(group, pub_key, EC_KEY_get_conv_form(key), &pPublicKey, ctx);

        pr = ECDSA_SIG_get0_r(sig);
        ps = ECDSA_SIG_get0_s(sig);
        ptECState->pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        ptECState->pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        if ( unlikely ( (ptECState->pbySignatureR == NULL) ||
                        (ptECState->pbySignatureS == NULL) ) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        ptECState->dwSignatureRSize = BN_bn2bin(pr, ptECState->pbySignatureR);
        ptECState->dwSignatureSSize = BN_bn2bin(ps, ptECState->pbySignatureS);

        switch(type) {
            case NID_sha1:
                ptECState->dwHashBits = 160;
                break;
            case NID_sha224:
                ptECState->dwHashBits = 224;
                break;
            case NID_sha256:
                ptECState->dwHashBits = 256;
                break;
            case NID_sha384:
                ptECState->dwHashBits = 384;
                break;
            case NID_sha512:
                ptECState->dwHashBits = 512;
                break;
            default:
                ptECState->dwHashBits = 0;
                break;
        }

        if( 0 != VMF_ECDSA_Verify(ptHandle, ptECState) ) {
            printf("VMF_ECDSA_Verify failed.\n");
            break;
        }

        ok = 1;
    } while (0);

    if (ptECState) {
        if (ptECState->pbySignatureR) {
            free(ptECState->pbySignatureR);
            ptECState->pbySignatureR = NULL;
            ptECState->dwSignatureRSize = 0;
        }
        if (ptECState->pbySignatureS) {
            free(ptECState->pbySignatureS);
            ptECState->pbySignatureS = NULL;
            ptECState->dwSignatureRSize = 0;
        }
    }

    if (ctx_started) {
        ctx_started = 0;
        BN_CTX_end(ctx);
    }
    BN_CTX_free(ctx);

    return ok;
}

int SecretSkin_ec_do_verify(const unsigned char *dgst, int dgst_len, const ECDSA_SIG *sig, EC_KEY *key)
{
    TECInfo *ptECInfo = NULL;
    unsigned int *pPrivKeyBlob = NULL;
    VMF_EC_HANDLE_T *ptHandle = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    const EC_GROUP *group = NULL;
    const EC_POINT *pub_key = NULL;
    BN_CTX *ctx = BN_CTX_new();
    const BIGNUM *pr = NULL, *ps = NULL;
    BIGNUM *px = NULL, *py = NULL;
    unsigned int dwPubLenX = 0, dwPubLenY = 0;
    unsigned int ctx_started = 0;
    int ok = 0;

    do {
        if( unlikely( (dgst == NULL) || (dgst_len <= 0) ||
                        (sig == NULL) || (key == NULL) ||
                        ((group = EC_KEY_get0_group(key)) == NULL) ||
                        ((pub_key = EC_KEY_get0_public_key(key)) == NULL) ||
                        ((ptECInfo = EC_KEY_get_ex_data(key, 0)) == NULL) ||
                        ((pPrivKeyBlob = EC_KEY_get_ex_data(key, 1)) == NULL)) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        ptHandle = ptECInfo->ptHandle;
        ptECState = &ptECInfo->tECState;

        if (!EC_KEY_can_sign(key)) {
            printf("%s(): ER curve does not support signing.\n", __func__);
            break;
        }

        pub_key = EC_KEY_get0_public_key(key);
        if(pub_key == NULL) {
            printf("%s(): Cannot get public key!\n", __func__);
            break;
        }

        group = EC_KEY_get0_group(key);
        if(group == NULL) {
            printf("%s(): Cannot get group!\n", __func__);
            break;
        }

        BN_CTX_start(ctx);
        ctx_started = 1;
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

        ptECState->pbyPublicEccX = (unsigned char*)calloc(1, BN_num_bytes(px));
        ptECState->pbyPublicEccY = (unsigned char*)calloc(1, BN_num_bytes(py));

        dwPubLenX = BN_bn2bin(px, ptECState->pbyPublicEccX);
        dwPubLenY = BN_bn2bin(py, ptECState->pbyPublicEccY);

        if(dwPubLenX != dwPubLenY) {
            printf("%s(): Public key X NOT equal to public key Y!\n", __func__);
            break;
        }

        ptECState->dwPublicEccSize = dwPubLenX;

        ptECState->pbyMessageData = sfzutf_discard_const(dgst);
        ptECState->dwMessageSize = (unsigned int)dgst_len;

        pr = ECDSA_SIG_get0_r(sig);
        ps = ECDSA_SIG_get0_s(sig);
        ptECState->pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        ptECState->pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        if ( unlikely ( (ptECState->pbySignatureR == NULL) ||
                        (ptECState->pbySignatureS == NULL) ) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        ptECState->dwSignatureRSize = BN_bn2bin(pr, ptECState->pbySignatureR);
        ptECState->dwSignatureSSize = BN_bn2bin(ps, ptECState->pbySignatureS);

        if( 0 != VMF_ECDSA_Do_Verify(ptHandle, ptECState) ) {
            printf("VMF_ECDSA_Do_Verify failed.\n");
            break;
        }

        ok = 1;
    } while (0);

    if (ptECState) {
        if (ptECState->pbySignatureR) {
            free(ptECState->pbySignatureR);
            ptECState->pbySignatureR = NULL;
            ptECState->dwSignatureRSize = 0;
        }
        if (ptECState->pbySignatureS) {
            free(ptECState->pbySignatureS);
            ptECState->pbySignatureS = NULL;
            ptECState->dwSignatureRSize = 0;
        }
    }

    if (ctx_started) {
        ctx_started = 0;
        BN_CTX_end(ctx);
    }
    BN_CTX_free(ctx);

    return ok;
}

void SecretSkin_ec_finish(EC_KEY *key)
{
    TECInfo *ptECInfo = EC_KEY_get_ex_data(key, 0);

    if(ptECInfo != NULL) {
        if (ptECInfo->tECState.pbySignatureR) {
            free(ptECInfo->tECState.pbySignatureR);
            ptECInfo->tECState.pbySignatureR = NULL;
            ptECInfo->tECState.dwSignatureRSize = 0;
        }
        if (ptECInfo->tECState.pbySignatureS) {
            free(ptECInfo->tECState.pbySignatureS);
            ptECInfo->tECState.pbySignatureS = NULL;
            ptECInfo->tECState.dwSignatureRSize = 0;
        }
        if (ptECInfo->tECState.pbyPrivateKeyBlobData) {
            free(ptECInfo->tECState.pbyPrivateKeyBlobData);
            ptECInfo->tECState.pbyPrivateKeyBlobData = NULL;
            ptECInfo->tECState.dwPrivateKeyBlobSize = 0;
        }
        if(ptECInfo->tECState.pbyPrivateData) {
            free(ptECInfo->tECState.pbyPrivateData);
            ptECInfo->tECState.pbyPrivateData = NULL;
            ptECInfo->tECState.dwPrivateDataSize = 0;
        }
        if (ptECInfo->tECState.pbyPublicEccX || ptECInfo->tECState.pbyPublicEccY) {
            if(ptECInfo->tECState.pbyPublicEccX) {
                free(ptECInfo->tECState.pbyPublicEccX);
                ptECInfo->tECState.pbyPublicEccX = NULL;
            }
            if (ptECInfo->tECState.pbyPublicEccY) {
                free(ptECInfo->tECState.pbyPublicEccY);
                ptECInfo->tECState.pbyPublicEccY = NULL;
            }
            ptECInfo->tECState.dwPublicEccSize = 0;
        }
        if (ptECInfo->ptHandle) {
            VMF_EC_Release(ptECInfo->ptHandle);
            ptECInfo->ptHandle = NULL;
        }
        free(ptECInfo);
        EC_KEY_set_ex_data(key, 0, NULL);
    }
}

int SecretSkin_ec_copy(EC_KEY *dest, const EC_KEY *src)
{
    int ok = 0;
    TECInfo *ptSrcECInfo = NULL, *ptDstECInfo = NULL;

    do {
        if ( unlikely( (NULL == dest) || (NULL == src) ) ) {
            printf("[%s:%u] Invalid inputs!\n", __func__, __LINE__);
            break;
        }

        if( (ptSrcECInfo = (TECInfo*)EC_KEY_get_ex_data(src, 0) ) == NULL ) {
            printf("[%s:%u] Invalid key with NULL Ex data!\n", __func__, __LINE__);
            break;
        }

        ptDstECInfo = (TECInfo *)calloc(1, sizeof(TECInfo));
        if ( unlikely(NULL == ptDstECInfo) ) {
            printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
            break;
        }
        EC_KEY_set_ex_data(dest, 0, ptDstECInfo);
        // TODO: Need to make sure using the same instance of VMF_EC_HANDLE_T leads no errors.
        memcpy(ptDstECInfo, ptSrcECInfo, sizeof(TECInfo));

        ok = 1;
    } while (0);

    return ok;
}

int SecretSkin_ec_set_group(EC_KEY *key, const EC_GROUP *grp)
{
    VMF_EC_INITOPT_T InitOpt;
    BIGNUM *p = NULL;
    BIGNUM *a = NULL;
    BIGNUM *b = NULL;
    BIGNUM *x = NULL;
    BIGNUM *y = NULL;
    BIGNUM *order = NULL;
    BIGNUM *cofactor = NULL;
    BN_CTX *ctx = NULL;
    const EC_GROUP *pGroup = grp;
    const EC_POINT *generator = NULL;
    TECInfo* ptECInfo = NULL;
    int param_len;//, len;
    unsigned int ctx_started = 0;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        if ( unlikely( (NULL == key) || (NULL == grp) ) ) {
            printf("%s(): Invalid inputs!\n", __func__);
            break;
        }
        if( (ptECInfo = (TECInfo*)EC_KEY_get_ex_data(key, 0) ) == NULL ) {
            printf("%s(): Invalid key with NULL Ex data!\n", __func__);
            break;
        }
        if ((ctx = BN_CTX_new()) == NULL) {
            printf("[%s:%u] BN_CTX_new == NULL.\n", __func__, __LINE__);
            break;
        }        

        //TODO: NOT sure param_len or len is equal to the length of CurveBits.
        //TODO: Must check.
        param_len = BN_num_bits(EC_GROUP_get0_order(pGroup));
        //len = EC_GROUP_get_degree(pGroup);
        //if (len > param_len)
        //    param_len = len;

        BN_CTX_start(ctx);
        ctx_started = 1;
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

        if (!EC_GROUP_get_curve(pGroup, p, a, b, ctx)) {
            printf("[%s:%u] EC_GROUP_get_curve fail.\n", __func__, __LINE__);
            break;
        }
        if ((generator = EC_GROUP_get0_generator(pGroup)) == NULL) {
            printf("[%s:%u] EC_GROUP_get0_generator fail.\n", __func__, __LINE__);
            break;
        }
        if (!EC_POINT_get_affine_coordinates(pGroup, generator, x, y, ctx)) {
            printf("[%s:%u] EC_POINT_get_affine_coordinates fail.\n", __func__, __LINE__);
            break;
        }
        if (!EC_GROUP_get_order(pGroup, order, ctx)) {
            printf("[%s:%u] EC_GROUP_get_order fail.\n", __func__, __LINE__);
            break;
        }

        if (!EC_GROUP_get_cofactor(pGroup, cofactor, ctx)) {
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

        if (ptECInfo->ptHandle) {
            VMF_EC_Release(ptECInfo->ptHandle);
            ptECInfo->ptHandle = NULL;
        }

        ptECInfo->ptHandle = VMF_EC_Init(&InitOpt);
        if(ptECInfo->ptHandle == NULL) {
            printf("[%s:%u] VMF_EC_Init failed.\n", __func__, __LINE__);
            break;
        }

        ok = 1;
    } while (0);

    free(InitOpt.tEcCurveRec.pbyOrder);
    free(InitOpt.tEcCurveRec.pbyECPointY);
    free(InitOpt.tEcCurveRec.pbyECPointX);
    free(InitOpt.tEcCurveRec.pbyB);
    free(InitOpt.tEcCurveRec.pbyA);
    free(InitOpt.tEcCurveRec.pbyP);

    if (ctx_started) {
        BN_CTX_end(ctx);
    }
    BN_CTX_free(ctx);

    return ok;
}

#if 0
int SecretSkin_ec_set_private(EC_KEY *key, const BIGNUM *priv_key)
{
    TECInfo* ptECInfo = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    int ok = 0;

    do {
        if ( unlikely( (NULL == key) || (NULL == priv_key) || (NULL == priv_key) ) ) {
            printf("%s(): Invalid inputs!\n", __func__);
            break;
        }
        if( (ptECInfo = (TECInfo*)EC_KEY_get_ex_data(key, 0) ) == NULL ) {
            printf("%s(): Invalid key with NULL Ex data!\n", __func__);
            break;
        }
        ptECState = &ptECInfo->tECState;
        if (ptECState->pbyPrivateData) {
            free(ptECState->pbyPrivateData);
            ptECState->pbyPrivateData = NULL;
            ptECState->dwPrivateDataSize = 0;
        }
        ptECState->pbyPrivateData = (unsigned char*)calloc(1, BN_num_bytes(priv_key));
        if (!ptECState->pbyPrivateData) {
            printf("[%s::%d]:out of memory!\n", __func__, __LINE__);
            break;
        }
        ptECState->dwPrivateDataSize = BN_bn2bin(priv_key, ptECState->pbyPrivateData);

        // TODO: Add VMF_EC API to update private key inside VMF handle.
        //printf("[%s:%u] priv_key = %s, priv_key_size = %u\n", __func__, __LINE__, ptECState->pbyPrivateData, ptECState->dwPrivateDataSize);

        ok = 1;
    } while (0);

    

    return ok;
}

int SecretSkin_ec_set_public(EC_KEY *key, const EC_POINT *pub_key)
{
#if 0
    TECInfo* ptECInfo = NULL;
    VMF_EC_STATE_T  *ptECState = NULL;
    const EC_GROUP *pGroup = NULL;
    BIGNUM *x = NULL, *y = NULL;
#endif
    int ok = 0;

    // FIXME: Not implement yet.
    do {
        if ( unlikely( (NULL == key) || (NULL == pub_key) ) ) {
            printf("%s(): Invalid inputs!\n", __func__);
            break;
        }
#if 0
        if( (ptECInfo = (TECInfo*)EC_KEY_get_ex_data(key, 0) ) == NULL ) {
            printf("%s(): Invalid key with NULL Ex data!\n", __func__);
            break;
        }
        ptECState = &ptECInfo->tECState;

        pGroup = EC_KEY_get0_group(key);
        if(!pGroup) {
            printf("%s(): EC_KEY_get0_group == NULL.\n", __func__);
            break;
        }

        x = BN_new();
        y = BN_new();
        if (!EC_POINT_get_affine_coordinates(pGroup, pub_key, x, y, NULL)) {
            printf("%s(): EC_POINT_get_affine_coordinates failed.\n", __func__);
            break;
        }
#endif   

        ok = 1;
    } while (0);
#if 0
    if (y) {
        BN_free(y);
    }
    if (x) {
        BN_free(x);
    }
#endif

    return ok;
}
#endif

int SecretSkin_eddsa_init(EVP_PKEY_CTX *ctx)
{
    unsigned char *p = sfzutf_discard_const(ECurve_25519_p);
    unsigned char *a = sfzutf_discard_const(ECurve_Ed25519_a);
    unsigned char *b = sfzutf_discard_const(ECurve_Ed25519_b);
    unsigned char *x = sfzutf_discard_const(ECurve_Ed25519_Gx);
    unsigned char *y = sfzutf_discard_const(ECurve_Ed25519_Gy);
    unsigned char *order = sfzutf_discard_const(ECurve_25519_n);
    TEDDSAInfo* ptEDDSAInfo = NULL;
    VMF_EC_INITOPT_T    InitOpt;
    int ok = 0;
    const char * g_ValTestAssociatedData_p = "Some Associated Data to satisfy the various AssetLoad operations, which is also used to initialize the Asset data, and it is must greater than 33 bytes";

    do {
        if( unlikely(ctx == NULL) ) {
            printf("[%s:%s:%u] ctx == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }

        if((ptEDDSAInfo = (TEDDSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            ptEDDSAInfo = (TEDDSAInfo *)calloc(1, sizeof(TEDDSAInfo));
            if (unlikely (ptEDDSAInfo == NULL) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            EVP_PKEY_CTX_set_data(ctx, ptEDDSAInfo);
        }

        memset(&InitOpt, 0, sizeof(InitOpt));
        InitOpt.tEcCurveRec.pbyP = p;
        InitOpt.tEcCurveRec.pbyA = a;
        InitOpt.tEcCurveRec.pbyB = b;
        InitOpt.tEcCurveRec.pbyECPointX = x;
        InitOpt.tEcCurveRec.pbyECPointY = y;
        InitOpt.tEcCurveRec.pbyOrder = order;
        InitOpt.tEcCurveRec.dwCurveBits = 255;
        InitOpt.tEcCurveRec.dwPLen = sizeof(ECurve_25519_p);
        InitOpt.tEcCurveRec.dwALen = sizeof(ECurve_Ed25519_a);
        InitOpt.tEcCurveRec.dwBLen = sizeof(ECurve_Ed25519_b);
        InitOpt.tEcCurveRec.dwECPointXLen = sizeof(ECurve_Ed25519_Gx);
        InitOpt.tEcCurveRec.dwECPointYLen = sizeof(ECurve_Ed25519_Gy);
        InitOpt.tEcCurveRec.dwOrderLen = sizeof(ECurve_25519_n);
        InitOpt.tEcCurveRec.Cofactor = 8;
        InitOpt.dwAssociatedDataLen = strlen(g_ValTestAssociatedData_p);
        InitOpt.pbyAssociatedData = sfzutf_discard_const(g_ValTestAssociatedData_p);

        ptEDDSAInfo->ptHandle = VMF_EdDSA_Init(&InitOpt);
        if(ptEDDSAInfo->ptHandle == NULL) {
            printf("[%s:%u] VMF_EdDsa_Init failed.\n", __func__, __LINE__);
            break;            
        }

        ok = 1;
    }while (0);

    if (!ok) {
        EVP_PKEY_CTX_set_data(ctx, NULL);
        free(ptEDDSAInfo);
    }
    
    return ok;
}

int SecretSkin_eddsa_keygen(EVP_PKEY_CTX *ctx, EVP_PKEY *pkey)
{
    TEDDSAInfo* ptEDDSAInfo = (TEDDSAInfo*)EVP_PKEY_CTX_get_data(ctx);
    VMF_EDDSA_STATE_T *ptEDDSAState = NULL;
    EVP_EDDSA_KEY *ptKey = NULL;
    int ok = 0;

    ptKey = (EVP_EDDSA_KEY *)calloc(1, sizeof(EVP_EDDSA_KEY));

    do {
        if( unlikely (ptEDDSAInfo == NULL) ) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        if( unlikely (ptKey == NULL) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }

        ptEDDSAState = &ptEDDSAInfo->tEDDSAState;

        if (ptEDDSAState->pbyPrivateData) {
            free(ptEDDSAState->pbyPrivateData);
            ptEDDSAState->pbyPrivateData = NULL;
            ptEDDSAState->dwPrivateDataSize = 0;
        }
        if (ptEDDSAState->pbyPublicData) {
            free(ptEDDSAState->pbyPublicData);
            ptEDDSAState->pbyPublicData = NULL;
            ptEDDSAState->dwPublicDataSize = 0;
        }

        //TODO: Replace hard code key size.
        ptEDDSAState->dwPublicDataSize = 32;//EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        ptEDDSAState->pbyPublicData = (unsigned char*)calloc(1, ptEDDSAState->dwPublicDataSize);

        if(VMF_EdDSA_Keygen(ptEDDSAInfo->ptHandle, ptEDDSAState) < 0) {
            printf("[%s:%u] VMF_EdDSA_Keygen fail.\n", __func__, __LINE__);
            break;
        }

        ptEDDSAState->dwPrivateKeyBlobSize+=20;
        ptKey->privkey = calloc(1, ptEDDSAState->dwPrivateKeyBlobSize);
        memcpy(ptKey->privkey, ptEDDSAState->pbyPrivateKeyBlobData, ptEDDSAState->dwPrivateKeyBlobSize);
        memcpy(ptKey->pubkey, ptEDDSAState->pbyPublicData, ptEDDSAState->dwPublicDataSize);

        if(EVP_PKEY_assign(pkey, EVP_PKEY_ED25519, ptKey) <= 0) {
            printf("[%s:%u] EVP_PKEY_assign failed.\n", __func__, __LINE__);
            break;
        }

        // Currently, the generated private key is "keyblob" and set this flag to 1 in order to notify
        // it's "privatekeyblob", not raw "privatekey", if we want to continue to use this EVP_PKEY_CTX to do sign/verify.
        // When this flag enabled, the privatekeyblob/public key data will not be acquire from outside when do sign/verify, using the key pair in EVP_PKEY_CTX instead.
        ptEDDSAState->bUsingPrivateKeyBlob = 1;

        ok = 1;
    }while (0);

    if (!ok) {
        free(ptKey);
        ptKey = NULL;
    }

    return ok;
}

int SecretSkin_eddsa_sign(EVP_PKEY_CTX *ctx, unsigned char *sig, size_t *siglen, const unsigned char *tbs, size_t tbslen)
{
    TEDDSAInfo *ptEDDSAInfo = NULL;
    VMF_EDDSA_HANDLE_T *ptHandle = NULL;
    VMF_EDDSA_STATE_T *ptEDDSAState = NULL;
    EVP_PKEY* pkey = NULL;
    EVP_EDDSA_KEY *pEDDSAkey = NULL;
    int *bPrivKeyBlob = NULL;
    int ok = 0;

    if(ctx == NULL) {
        printf("ctx is NULL! \n");
        return 0;
    }

    pkey = EVP_PKEY_CTX_get0_pkey(ctx);
    if(pkey == NULL) {
        printf("EVP_PKEY_CTX_get0_pkey is NULL! \n");
        return 0;
    }

    do {
        if(sig == NULL && siglen != NULL) {
            *siglen = EVP_PKEY_size(pkey);
            return 1;
        } else if ( unlikely(
                       (sig == NULL) || (siglen == NULL) ||
                       (tbs == NULL) || (tbslen == 0) ||
                       ((ptEDDSAInfo  = EVP_PKEY_CTX_get_data(ctx)) == NULL) ) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        ptHandle = ptEDDSAInfo->ptHandle;
        ptEDDSAState = &ptEDDSAInfo->tEDDSAState;

        ptEDDSAState->pbyMessageData = sfzutf_discard_const(tbs);
        ptEDDSAState->dwMessageSize = (unsigned int)tbslen;

        if(ptEDDSAState->bUsingPrivateKeyBlob == 0) {
            pEDDSAkey = (EVP_EDDSA_KEY*)EVP_PKEY_get0(pkey);
            ptEDDSAState->pbyPrivateData = pEDDSAkey->privkey;
            ptEDDSAState->pbyPublicData = pEDDSAkey->pubkey;
            ptEDDSAState->dwPublicDataSize = EVP_PKEY_size(pkey)/2;

            bPrivKeyBlob = EVP_PKEY_CTX_get_app_data(ctx);

            if((bPrivKeyBlob != NULL) && (*bPrivKeyBlob == 1)) {
                ptEDDSAState->dwPrivateDataSize = EVP_PKEY_size(pkey)/2+20;
            } else {
                ptEDDSAState->dwPrivateDataSize = EVP_PKEY_size(pkey)/2;
            }
#if 0
            ret = EVP_PKEY_get_raw_private_key(pkey, NULL, &dwKeySize);

            if(ret <= 0) {
                printf("Get private key length failed.\n");
                break;
            } else {
                printf("Get private key length successfully. Length = %lu\n", dwKeySize);
            }

            if(dwKeySize > 0) {
                priKey = calloc(1, dwKeySize);
                if(priKey == NULL) {
                    printf("priKey allocate failed.\n");
                    break;
                }
            }

            ret = EVP_PKEY_get_raw_private_key(pkey, priKey, &dwKeySize);

            if(ret <= 0) {
                printf("EVP_PKEY_get_raw_private_key failed.\n");
                break;
            } else {
                printf("EVP_PKEY_get_raw_private_key successfully.\n");
            }

            ptEDDSAState->pbyPrivateData = priKey;
            ptEDDSAState->dwPrivateDataSize = dwKeySize;

            ret = EVP_PKEY_get_raw_public_key(pkey, NULL, &dwKeySize);

            if(ret <= 0) {
                printf("Get public key length failed.\n");
                break;
            } else {
                printf("Get public key length successfully. Length = %lu\n", dwKeySize);
            }

            if(dwKeySize > 0) {
                pubKey = calloc(1, dwKeySize);
                if(pubKey == NULL) {
                    printf("pubKey allocate failed.\n");
                    break;
                }
            }

            ret = EVP_PKEY_get_raw_public_key(pkey, pubKey, &dwKeySize);

            if(ret <= 0) {
                printf("EVP_PKEY_get_raw_public_key failed.\n");
                break;
            } else {
                printf("EVP_PKEY_get_raw_public_key successfully.\n");
            }

            ptEDDSAState->pbyPublicData = pubKey;
            ptEDDSAState->dwPublicDataSize = dwKeySize;
#endif
        }
#if 0
        //////////////////////////////////////////////////////////////////////
        // For debug
        static const uint8_t Vector_EdDSA_96_PrivateKey[] =
        {
            0xAC, 0xBD, 0xFE, 0x5E, 0x19, 0xE3, 0x94, 0xA9, 0x75, 0xCD, 0xA2, 0x73, 0x5D, 0x4A, 0xB0, 0xA3,
            0x13, 0x9F, 0x74, 0x74, 0x0A, 0x30, 0x4B, 0xDD, 0x77, 0xC9, 0xFB, 0xD3, 0xA3, 0xE3, 0xDC, 0x3A
        };
        static const uint8_t Vector_EdDSA_96_PublicKey[] =
        {
            0x19, 0xAC, 0xF5, 0xCF, 0x54, 0x3E, 0xE8, 0x27, 0x01, 0x02, 0x5E, 0x38, 0x2E, 0xA5, 0x96, 0xF5,
            0x0B, 0x7F, 0x40, 0xC6, 0x45, 0x48, 0xC7, 0xD5, 0x51, 0x48, 0xD6, 0x18, 0x1F, 0x9B, 0xF1, 0x6F
        };
        printf("dwKeySize = %lu\n", dwKeySize);
        memcpy(ptEDDSAState->pbyPrivateData, Vector_EdDSA_96_PrivateKey, dwKeySize);
        memcpy(ptEDDSAState->pbyPublicData, Vector_EdDSA_96_PublicKey, dwKeySize);

        //////////////////////////////////////////////////////////////////////
#endif

        if( 0 != VMF_EdDSA_Do_Sign(ptHandle, ptEDDSAState) ) {
            printf("VMF_EdDSA_Do_Sign failed\n");
            break;
        }

        memcpy(sig, ptEDDSAState->pbySignatureR, ptEDDSAState->dwSignatureRSize);
        memcpy(sig+ptEDDSAState->dwSignatureRSize, ptEDDSAState->pbySignatureS, ptEDDSAState->dwSignatureSSize);
        *siglen = ptEDDSAState->dwSignatureRSize + ptEDDSAState->dwSignatureSSize;

        ok = 1;
    }while (0);

    if (ptEDDSAState) {
        if (ptEDDSAState->pbySignatureR) {
            free(ptEDDSAState->pbySignatureR);
            ptEDDSAState->pbySignatureR = NULL;
        }
        if (ptEDDSAState->pbySignatureS) {
            free(ptEDDSAState->pbySignatureS);
            ptEDDSAState->pbySignatureS = NULL;
        }
    }
    
    if(bPrivKeyBlob) {
        *bPrivKeyBlob = 0;
        EVP_PKEY_CTX_set_app_data(ctx, bPrivKeyBlob);
    }

    return ok;
}

int SecretSkin_eddsa_verify(EVP_PKEY_CTX *ctx, const unsigned char *sig, size_t siglen, const unsigned char *tbs, size_t tbslen)
{
    TEDDSAInfo *ptEDDSAInfo = NULL;
    VMF_EDDSA_HANDLE_T *ptHandle = NULL;
    VMF_EDDSA_STATE_T *ptEDDSAState = NULL;
    EVP_PKEY* pkey = NULL;
    size_t dwKeySize = 0;
    uint8_t *pubKey = NULL;
    int ok = 0, ret = 0;

    do {
        if( unlikely( (ctx == NULL) || 
                       (sig == NULL) || (siglen == 0) ||
                       (tbs == NULL) || (tbslen == 0) ||
                       ((ptEDDSAInfo  = EVP_PKEY_CTX_get_data(ctx)) == NULL) ) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        ptHandle = ptEDDSAInfo->ptHandle;
        ptEDDSAState = &ptEDDSAInfo->tEDDSAState;

        ptEDDSAState->pbyMessageData = sfzutf_discard_const(tbs);
        ptEDDSAState->dwMessageSize = (unsigned int)tbslen;

        if(siglen != 64) {
            printf("Signature size incorrect.\n");
            break;
        }

        if(ptEDDSAInfo->tEDDSAState.bUsingPrivateKeyBlob == 0) {
            pkey = EVP_PKEY_CTX_get0_pkey(ctx);

            if(pkey == NULL) {
                printf("No pkey available.\n");
                return 0;
            }

            ret = EVP_PKEY_get_raw_public_key(pkey, NULL, &dwKeySize);

            if(ret <= 0) {
                printf("Get public key length failed.\n");
                break;
            }

            if(dwKeySize > 0) {
                pubKey = calloc(1, dwKeySize);
                if(pubKey == NULL) {
                    printf("pubKey allocate failed.\n");
                    break;
                }
            }

            ret = EVP_PKEY_get_raw_public_key(pkey, pubKey, &dwKeySize);

            if(ret <= 0) {
                printf("EVP_PKEY_get_raw_public_key failed.\n");
                break;
            }

            ptEDDSAState->pbyPublicData = pubKey;
            ptEDDSAState->dwPublicDataSize = dwKeySize;
        }

        ptEDDSAState->dwSignatureRSize = ptEDDSAState->dwSignatureSSize = siglen /2;
        ptEDDSAState->pbySignatureR = (unsigned char*)calloc(1, ptEDDSAState->dwSignatureRSize);
        ptEDDSAState->pbySignatureS = (unsigned char*)calloc(1, ptEDDSAState->dwSignatureSSize);
        if (!ptEDDSAState->pbySignatureR || !ptEDDSAState->pbySignatureS) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        
        memcpy(ptEDDSAState->pbySignatureR, sig, ptEDDSAState->dwSignatureRSize);
        memcpy(ptEDDSAState->pbySignatureS, sig+ptEDDSAState->dwSignatureRSize, ptEDDSAState->dwSignatureSSize);

        if( 0 != VMF_EdDSA_Do_Verify(ptHandle, ptEDDSAState) ) {
            printf("VMF_EdDSA_Do_Verify failed.\n");
            break;
        }

        ok = 1;
    }while (0);

    if (ptEDDSAState) {
        if (ptEDDSAState->pbySignatureR) {
            free(ptEDDSAState->pbySignatureR);
            ptEDDSAState->pbySignatureR = NULL;
        }
        if (ptEDDSAState->pbySignatureS) {
            free(ptEDDSAState->pbySignatureS);
            ptEDDSAState->pbySignatureS = NULL;
        }
    }
    return ok;
}

void SecretSkin_eddsa_cleanup(EVP_PKEY_CTX *ctx)
{
    TEDDSAInfo *ptEDDSAInfo = (TEDDSAInfo *)EVP_PKEY_CTX_get_data(ctx);

    if(ptEDDSAInfo != NULL) {
        VMF_EdDSA_Release(ptEDDSAInfo->ptHandle);
        free(ptEDDSAInfo);
        EVP_PKEY_CTX_set_data(ctx, NULL);
    }
}

int SecretSkin_x25519_init(EVP_PKEY_CTX *ctx)
{
    unsigned char *p = sfzutf_discard_const(ECurve_25519_p);
    unsigned char *a = sfzutf_discard_const(ECurve_25519_a);
    unsigned char *b = sfzutf_discard_const(ECurve_25519_b);
    unsigned char *x = sfzutf_discard_const(ECurve_25519_Gx);
    unsigned char *y = sfzutf_discard_const(ECurve_25519_Gy);
    unsigned char *order = sfzutf_discard_const(ECurve_25519_n);
    TEDDSAInfo* ptEDDSAInfo = NULL;
    VMF_EC_INITOPT_T    InitOpt;
    int ok = 0;
    const char * g_ValTestAssociatedData_p = "Some Associated Data to satisfy the various AssetLoad operations, which is also used to initialize the Asset data, and it is must greater than 33 bytes";

    do {
        if( unlikely(ctx == NULL) ) {
            printf("[%s:%s:%u] ctx == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }

        if((ptEDDSAInfo = (TEDDSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            ptEDDSAInfo = (TEDDSAInfo *)calloc(1, sizeof(TEDDSAInfo));
            if (unlikely (ptEDDSAInfo == NULL) ) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            EVP_PKEY_CTX_set_data(ctx, ptEDDSAInfo);
        }

        memset(&InitOpt, 0, sizeof(InitOpt));
        InitOpt.tEcCurveRec.pbyP = p;
        InitOpt.tEcCurveRec.pbyA = a;
        InitOpt.tEcCurveRec.pbyB = b;
        InitOpt.tEcCurveRec.pbyECPointX = x;
        InitOpt.tEcCurveRec.pbyECPointY = y;
        InitOpt.tEcCurveRec.pbyOrder = order;
        InitOpt.tEcCurveRec.dwCurveBits = 255;
        InitOpt.tEcCurveRec.dwPLen = sizeof(ECurve_25519_p);
        InitOpt.tEcCurveRec.dwALen = sizeof(ECurve_25519_a);
        InitOpt.tEcCurveRec.dwBLen = sizeof(ECurve_25519_b);
        InitOpt.tEcCurveRec.dwECPointXLen = sizeof(ECurve_25519_Gx);
        InitOpt.tEcCurveRec.dwECPointYLen = sizeof(ECurve_25519_Gy);
        InitOpt.tEcCurveRec.dwOrderLen = sizeof(ECurve_25519_n);
        InitOpt.tEcCurveRec.Cofactor = 8;
        InitOpt.dwAssociatedDataLen = strlen(g_ValTestAssociatedData_p);
        InitOpt.pbyAssociatedData = sfzutf_discard_const(g_ValTestAssociatedData_p);

        ptEDDSAInfo->ptHandle = VMF_x25519_Init(&InitOpt);
        if(ptEDDSAInfo->ptHandle == NULL) {
            printf("[%s:%u] VMF_x25519_Init failed.\n", __func__, __LINE__);
            break;
        }

        ok = 1;
    }while (0);

    if (!ok) {
        EVP_PKEY_CTX_set_data(ctx, NULL);
        free(ptEDDSAInfo);
    }

    return ok;
}

int SecretSkin_x25519_keygen(EVP_PKEY_CTX *ctx, EVP_PKEY *pkey)
{
    TEDDSAInfo* ptEDDSAInfo = (TEDDSAInfo*)EVP_PKEY_CTX_get_data(ctx);
    VMF_EDDSA_STATE_T tEDDSAState;
    EVP_EDDSA_KEY *ptKey = NULL;
    int ok = 0;

    memset(&tEDDSAState, 0, sizeof(VMF_EDDSA_STATE_T));
    ptKey = (EVP_EDDSA_KEY *)calloc(1, sizeof(EVP_EDDSA_KEY));

    do {
        if( unlikely (ptEDDSAInfo == NULL) ) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        if( unlikely (ptKey == NULL) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }

        if (tEDDSAState.pbyPrivateData) {
            free(tEDDSAState.pbyPrivateData);
            tEDDSAState.pbyPrivateData = NULL;
            tEDDSAState.dwPrivateDataSize = 0;
        }
        if (tEDDSAState.pbyPublicData) {
            free(tEDDSAState.pbyPublicData);
            tEDDSAState.pbyPublicData = NULL;
            tEDDSAState.dwPublicDataSize = 0;
        }

        //TODO: Replace hard code key size.
        tEDDSAState.dwPublicDataSize = 32;//EC_GROUP_order_bits(EC_KEY_get0_group(key))+7)/8;
        tEDDSAState.pbyPublicData = (unsigned char*)calloc(1, tEDDSAState.dwPublicDataSize);

        if(VMF_x25519_Keygen(ptEDDSAInfo->ptHandle, &tEDDSAState) < 0) {
            printf("[%s:%u] VMF_x25519_Keygen fail.\n", __func__, __LINE__);
            break;
        }

        ptKey->privkey = calloc(1, tEDDSAState.dwPrivateKeyBlobSize);
        memcpy(ptKey->privkey, tEDDSAState.pbyPrivateKeyBlobData, tEDDSAState.dwPrivateKeyBlobSize);
        memcpy(ptKey->pubkey, tEDDSAState.pbyPublicData, tEDDSAState.dwPublicDataSize);

        if(EVP_PKEY_assign(pkey, EVP_PKEY_X25519, ptKey) <= 0) {
            printf("[%s:%u] EVP_PKEY_assign failed.\n", __func__, __LINE__);
            break;
        }

        // Currently, the generated private key is "keyblob" and set this flag to 1 in order to notify
        // it's "privatekeyblob", not raw "privatekey", if we want to continue to use this EVP_PKEY_CTX to do sign/verify.
        // When this flag enabled, the privatekeyblob/public key data will not be acquire from outside when do sign/verify, using the key pair in EVP_PKEY_CTX instead.
        tEDDSAState.bUsingPrivateKeyBlob = 1;

        ok = 1;
    }while (0);

    if (!ok) {
        free(ptKey);
        ptKey = NULL;
    }

    return ok;
}

int SecretSkin_x25519_compute_key(EVP_PKEY_CTX *ctx, unsigned char *pSecret, size_t *pSecretlen)
{
    int ret = 0;
    TEDDSAInfo* ptEDDSAInfo = NULL;
    VMF_EDDSA_STATE_T tEDDSAState;
    EVP_PKEY *pkey_in_ctx = NULL;
    EVP_PKEY *pPeerKey_in_ctx = NULL;
    EVP_EDDSA_KEY *ptEddsaKey = NULL, *ptEddsaPeerKey = NULL;

    memset(&tEDDSAState, 0, sizeof(VMF_EDDSA_STATE_T));

    do {
        if( unlikely( (ctx == NULL) ||
                        ((ptEDDSAInfo = EVP_PKEY_CTX_get_data(ctx)) == NULL))) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        if(pSecretlen == NULL) {
            printf("[%s:%u] pSecretlen == NULL ! \n", __func__, __LINE__);
            break;
        }

        if((pkey_in_ctx = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_CTX_get0_pkey failed.\n", __func__, __LINE__);
            break;
        }

        if((pPeerKey_in_ctx = EVP_PKEY_CTX_get0_peerkey(ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_CTX_get0_peerkey failed.\n", __func__, __LINE__);
            break;
        }

        if((ptEddsaKey = (EVP_EDDSA_KEY*)EVP_PKEY_get0(pkey_in_ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get0 failed.\n", __func__, __LINE__);
            break;
        }

        if((ptEddsaPeerKey = (EVP_EDDSA_KEY*)EVP_PKEY_get0(pPeerKey_in_ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get0 failed.\n", __func__, __LINE__);
            break;
        }

        if(!pSecret && pSecretlen) {
            *pSecretlen = 32;
            return 1;
        }

        if(tEDDSAState.pbyPeerPublicData) {
            free(tEDDSAState.pbyPeerPublicData);
        }
        tEDDSAState.dwPeerPublicDataSize = 0;

        tEDDSAState.dwPrivateDataSize = 32+20;
        tEDDSAState.pbyPrivateData = calloc(1, tEDDSAState.dwPrivateDataSize);
        memcpy(tEDDSAState.pbyPrivateData, ptEddsaKey->privkey, tEDDSAState.dwPrivateDataSize);

        tEDDSAState.dwPublicDataSize = 32;
        tEDDSAState.pbyPublicData = calloc(1, tEDDSAState.dwPublicDataSize);
        memcpy(tEDDSAState.pbyPublicData, ptEddsaKey->pubkey, tEDDSAState.dwPublicDataSize);

        tEDDSAState.dwPeerPublicDataSize = 32;
        tEDDSAState.pbyPeerPublicData = calloc(1, tEDDSAState.dwPeerPublicDataSize);
        memcpy(tEDDSAState.pbyPeerPublicData, ptEddsaPeerKey->pubkey, tEDDSAState.dwPeerPublicDataSize);

        if (0 != VMF_x25519_Compute_Key(ptEDDSAInfo->ptHandle, &tEDDSAState) ) {
            printf("[%s:%u] VMF_25519_Compute_Key failed.\n", __func__, __LINE__);
            free(tEDDSAState.pbyPeerPublicData);
            tEDDSAState.pbyPeerPublicData = NULL;
            tEDDSAState.dwPeerPublicDataSize = 0;
            break;
        }

        if((tEDDSAState.dwSharedSecretSize == 0) || (tEDDSAState.pbySharedSecret == NULL)) {
            printf("[%s:%u] Generate shared secret failed.\n", __func__, __LINE__);
            break;
        }

        *pSecretlen = tEDDSAState.dwSharedSecretSize;
        memcpy(pSecret, tEDDSAState.pbySharedSecret, tEDDSAState.dwSharedSecretSize);

        free(tEDDSAState.pbySharedSecret);
        tEDDSAState.pbySharedSecret = NULL;
        tEDDSAState.dwSharedSecretSize = 0;

        ret = 1;
    } while (0);

    return ret;
}

static int SecretSkin_x25519_ctrl(EVP_PKEY_CTX *ctx, int type, int p1, void *p2)
{
    (void)ctx;
    (void)type;
    (void)p1;
    (void)p2;

    return 1;
}

void SecretSkin_x25519_cleanup(EVP_PKEY_CTX *ctx)
{
    TEDDSAInfo *ptEDDSAInfo = (TEDDSAInfo *)EVP_PKEY_CTX_get_data(ctx);

    if(ptEDDSAInfo != NULL) {
        VMF_x25519_Release(ptEDDSAInfo->ptHandle);
        free(ptEDDSAInfo);
        EVP_PKEY_CTX_set_data(ctx, NULL);
    }
}

EC_KEY_METHOD* SecretSkin_load_ec_key_md()
{
    if(SecretSkin_ec_key_md == NULL) {
        SecretSkin_ec_key_md = EC_KEY_METHOD_new(NULL);
    }
    return Loading_SecretSkin_ec_key_md();
}

void SecretSkin_free_ec_key_md()
{
    EC_KEY_METHOD_free(SecretSkin_ec_key_md);
}

EVP_PKEY_METHOD* SecretSkin_load_eddsa_md()
{
    if(SecretSkin_eddsa_ed25519_md == NULL) {
        SecretSkin_eddsa_ed25519_md = EVP_PKEY_meth_new(EVP_PKEY_ED25519, 0);
    }
    return Loading_SecretSkin_eddsa_ed25519_md();
}

void SecretSkin_free_eddsa_md()
{
    EVP_PKEY_meth_free(SecretSkin_eddsa_ed25519_md);
}

EVP_PKEY_METHOD* SecretSkin_load_x25519_md()
{
    if(SecretSkin_x25519_md == NULL) {
        SecretSkin_x25519_md = EVP_PKEY_meth_new(EVP_PKEY_X25519, 0);
    }
    return Loading_SecretSkin_x25519_md();
}

void SecretSkin_free_x25519_md()
{
    EVP_PKEY_meth_free(SecretSkin_x25519_md);
}

EC_KEY_METHOD* Loading_SecretSkin_ec_key_md()
{
    EC_KEY_METHOD_set_init(SecretSkin_ec_key_md, 
                            SecretSkin_ec_init, 
                            SecretSkin_ec_finish, 
                            SecretSkin_ec_copy, 
                            SecretSkin_ec_set_group, 
                            NULL, //SecretSkin_ec_set_private,
                            NULL); //SecretSkin_ec_set_public);
    EC_KEY_METHOD_set_keygen(SecretSkin_ec_key_md, SecretSkin_ec_keygen);
    EC_KEY_METHOD_set_compute_key(SecretSkin_ec_key_md, SecretSkin_ecdh_compute_key);
    EC_KEY_METHOD_set_sign(SecretSkin_ec_key_md, SecretSkin_ec_sign, NULL, SecretSkin_ec_do_sign);
    EC_KEY_METHOD_set_verify(SecretSkin_ec_key_md, SecretSkin_ec_verify, SecretSkin_ec_do_verify);

    return SecretSkin_ec_key_md;
}

EVP_PKEY_METHOD* Loading_SecretSkin_eddsa_ed25519_md()
{
    EVP_PKEY_meth_set_init(SecretSkin_eddsa_ed25519_md, SecretSkin_eddsa_init);
    EVP_PKEY_meth_set_keygen(SecretSkin_eddsa_ed25519_md, NULL, SecretSkin_eddsa_keygen);
    EVP_PKEY_meth_set_sign(SecretSkin_eddsa_ed25519_md, NULL, SecretSkin_eddsa_sign);
    EVP_PKEY_meth_set_verify(SecretSkin_eddsa_ed25519_md, NULL, SecretSkin_eddsa_verify);
    EVP_PKEY_meth_set_cleanup(SecretSkin_eddsa_ed25519_md, SecretSkin_eddsa_cleanup);

    return SecretSkin_eddsa_ed25519_md;
}

EVP_PKEY_METHOD* Loading_SecretSkin_x25519_md()
{
    EVP_PKEY_meth_set_init(SecretSkin_x25519_md, SecretSkin_x25519_init);
    EVP_PKEY_meth_set_keygen(SecretSkin_x25519_md, NULL, SecretSkin_x25519_keygen);
    EVP_PKEY_meth_set_derive(SecretSkin_x25519_md, NULL, SecretSkin_x25519_compute_key);
    EVP_PKEY_meth_set_ctrl(SecretSkin_x25519_md, SecretSkin_x25519_ctrl, NULL);
    EVP_PKEY_meth_set_cleanup(SecretSkin_x25519_md, SecretSkin_x25519_cleanup);

    return SecretSkin_x25519_md;
}
#endif
