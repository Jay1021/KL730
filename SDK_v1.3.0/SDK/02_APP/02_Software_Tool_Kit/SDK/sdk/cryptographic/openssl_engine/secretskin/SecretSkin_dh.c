#include "SecretSkin_dh.h"
#include <string.h>

EVP_PKEY_METHOD *SecretSkin_dh_md = NULL;

int SecretSkin_dh_init(EVP_PKEY_CTX *ctx)
{
    VMF_DH_INITOPT_T    tInitOpt;
    EVP_PKEY *pkey_in_ctx = NULL;
    DH* dh = NULL;
    const BIGNUM *pBnP = NULL;
    const BIGNUM *pBnQ = NULL;
    const BIGNUM *pBnG = NULL;
    TDHInfo *ptDHInfo = NULL;
    const char * pszValTestAssociatedData_p = "Some Associated Data to satisfy the various AssetLoad operations, which is also used to initialize the Asset data, and it is must greater than 33 bytes";
    int ok = 0;

    do {
        if(ctx == NULL) {
            printf("[%s:%u] ctx is NULL.\n", __func__, __LINE__);
            return 0;
        }
        if( (ptDHInfo = (TDHInfo*)EVP_PKEY_CTX_get_data(ctx) ) == NULL ) {
            ptDHInfo = (TDHInfo *)calloc(1, sizeof(TDHInfo));
            if ( unlikely(NULL == ptDHInfo) ) {
                printf("[%s:%u] Out of memory!\n", __func__, __LINE__);
                break;
            }
            EVP_PKEY_CTX_set_data(ctx, ptDHInfo);
        }

        if((pkey_in_ctx = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_CTX_get0_pkey failed.\n", __func__, __LINE__);
            break;
        }

        if((dh = EVP_PKEY_get0_DH(pkey_in_ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get0_DH failed.\n", __func__, __LINE__);
            break;
        }

        pBnP = DH_get0_p(dh);
        pBnQ = DH_get0_q(dh);
        pBnG = DH_get0_g(dh);

        if(pBnP == NULL || pBnQ == NULL || pBnG == NULL) {
            printf("[%s:%u] Get p or q or g failed.\n", __func__, __LINE__);
            break;
        }

        printf("DH_bits = %u\n", DH_bits(dh));
        printf("N_bits = %u\n", BN_num_bytes(pBnQ)*8);

        tInitOpt.dwPLen = BN_num_bytes(pBnP);
        tInitOpt.dwQLen = BN_num_bytes(pBnQ);
        tInitOpt.dwGLen = BN_num_bytes(pBnG);

        tInitOpt.pbyP = (unsigned char*)calloc(1, tInitOpt.dwPLen);
        tInitOpt.pbyQ = (unsigned char*)calloc(1, tInitOpt.dwQLen);
        tInitOpt.pbyG = (unsigned char*)calloc(1, tInitOpt.dwGLen);

        BN_bn2bin(pBnP, tInitOpt.pbyP);
        BN_bn2bin(pBnQ, tInitOpt.pbyQ);
        BN_bn2bin(pBnG, tInitOpt.pbyG);

        tInitOpt.dwLBits = DH_bits(dh);
        tInitOpt.dwNBits = BN_num_bytes(pBnQ) * 8;

        tInitOpt.dwAssociatedDataLen = strlen(pszValTestAssociatedData_p);
        tInitOpt.pbyAssociatedData = sfzutf_discard_const(pszValTestAssociatedData_p);

        ptDHInfo->ptHandle = VMF_DH_Init(&tInitOpt);
        if(ptDHInfo->ptHandle == NULL) {
            printf("[%s:%u] VMF_DH_Init failed.\n", __func__, __LINE__);
            break;
        }
        ok = 1;
    } while(0);

    if (!ok) {
        EVP_PKEY_CTX_set_data(ctx, NULL);
        free(ptDHInfo);
    }

    return 1;
}

int SecretSkin_dh_generate_key(EVP_PKEY_CTX *ctx, EVP_PKEY *pkey)
{
    TDHInfo *ptDHInfo = NULL;
    VMF_DH_STATE_T  *ptDHState = NULL;
    BIGNUM *pPrivateBN = NULL, *pPublicBN = NULL;
    EVP_PKEY *pKeyInCtx = NULL;
    DH *dh = NULL;
    int ok = 0;

    do {
        if( unlikely( (ctx == NULL) ||
                        ((ptDHInfo = EVP_PKEY_CTX_get_data(ctx)) == NULL))) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        pKeyInCtx = EVP_PKEY_CTX_get0_pkey(ctx);
        if(pKeyInCtx == NULL) {
            printf("pKeyInCtx == NULL! \n");
            break;
        }

        if((dh = EVP_PKEY_get1_DH(pKeyInCtx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get1_DH failed.\n", __func__, __LINE__);
            break;
        }

        ptDHState = &ptDHInfo->tDHState;

        if (ptDHState->pbyPrivateData) {
            free(ptDHState->pbyPrivateData);
            ptDHState->pbyPrivateData = NULL;
            ptDHState->dwPrivateDataSize = 0;
        }
        if (ptDHState->pbyPublicData) {
            free(ptDHState->pbyPublicData);
            ptDHState->pbyPublicData = NULL;
            ptDHState->dwPublicDataSize = 0;
        }
        if (ptDHState->pbySharedSecret) {
            free(ptDHState->pbySharedSecret);
            ptDHState->pbySharedSecret = NULL;
            ptDHState->dwSharedSecretSize = 0;
        }

        if ( 0 != VMF_DH_GenKeyPair(ptDHInfo->ptHandle, ptDHState) ) {
            printf("[%s:%u] VMF_DH_GenKeyPair failed.\n", __func__, __LINE__);
            break;
        }

        pPrivateBN = BN_new();
        pPublicBN = BN_new();

        BN_bin2bn(ptDHState->pbyPrivateData, ptDHState->dwPrivateDataSize, pPrivateBN);
        BN_bin2bn(ptDHState->pbyPublicData, ptDHState->dwPublicDataSize, pPublicBN);

        DH_set0_key(dh, pPublicBN, pPrivateBN);

        if(EVP_PKEY_assign(pkey, EVP_PKEY_DH, dh) <= 0) {
            printf("[%s:%u] EVP_PKEY_assign failed.\n", __func__, __LINE__);
            break;
        }

        ok = 1;
    } while(0);

    if (!ok) {
        if(dh) {
            DH_free(dh);
            dh = NULL;
        }
    }

    return ok;
}

int SecretSkin_dh_compute_key(EVP_PKEY_CTX *ctx, unsigned char *key, size_t *keylen)
{
    int ret = 0;
    TDHInfo* ptDHInfo = NULL;
    EVP_PKEY *pkey_in_ctx = NULL;
    EVP_PKEY *pPeerKey_in_ctx = NULL;
    DH* dh = NULL, *peerdh = NULL;
    VMF_DH_STATE_T  *ptDHState;
    const BIGNUM *pBNPrivateKey = NULL;
    const BIGNUM *pBNPeerPublicKey = NULL;

    do {
        if( unlikely( (ctx == NULL) ||
                        ((ptDHInfo = EVP_PKEY_CTX_get_data(ctx)) == NULL))) {
            printf("[%s:%u] EVP_PKEY_CTX_get_data fail.\n", __func__, __LINE__);
            break;
        }

        if(keylen == NULL) {
            printf("[%s:%u] keylen == NULL ! \n", __func__, __LINE__);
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

        if((dh = EVP_PKEY_get0_DH(pkey_in_ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get0_DH failed.\n", __func__, __LINE__);
            break;
        }

        if((peerdh = EVP_PKEY_get0_DH(pPeerKey_in_ctx)) == NULL) {
            printf("[%s:%u] EVP_PKEY_get0_DH failed.\n", __func__, __LINE__);
            break;
        }

        ptDHState = &ptDHInfo->tDHState;

        if(!key && keylen) {
            *keylen = DH_size(dh);
            return 1;
        }

        if (ptDHState->pbyPrivateData) {
            free(ptDHState->pbyPrivateData);
            ptDHState->pbyPrivateData = NULL;
            ptDHState->dwPrivateDataSize = 0;
        }
        if (ptDHState->pbyPeerPublicData) {
            free(ptDHState->pbyPeerPublicData);
            ptDHState->pbyPeerPublicData= NULL;
            ptDHState->dwPeerPublicDataSize = 0;
        }

        pBNPrivateKey = DH_get0_priv_key(dh);

        ptDHState->dwPrivateDataSize = (unsigned int)BN_num_bytes(pBNPrivateKey);
        ptDHState->pbyPrivateData = calloc(1, ptDHState->dwPrivateDataSize);
        BN_bn2bin(pBNPrivateKey, ptDHState->pbyPrivateData);

        pBNPeerPublicKey = DH_get0_pub_key(peerdh);

        ptDHState->dwPeerPublicDataSize = (unsigned int)BN_num_bytes(pBNPeerPublicKey);
        ptDHState->pbyPeerPublicData = calloc(1, ptDHState->dwPeerPublicDataSize);
        BN_bn2bin(pBNPeerPublicKey, ptDHState->pbyPeerPublicData);

        if (0 != VMF_DH_Compute_Key(ptDHInfo->ptHandle, ptDHState) ) {
            printf("[%s:%u] VMF_DH_Compute_Key failed.\n", __func__, __LINE__);
            free(ptDHState->pbyPeerPublicData);
            ptDHState->pbyPeerPublicData = NULL;
            ptDHState->dwPeerPublicDataSize = 0;
            break;
        }

        if((ptDHState->dwSharedSecretSize == 0) || (ptDHState->pbySharedSecret == NULL)) {
            printf("[%s:%u] Generate shared secret failed.\n", __func__, __LINE__);
            break;
        }

        *keylen = ptDHState->dwSharedSecretSize;
        memcpy(key, ptDHState->pbySharedSecret, ptDHState->dwSharedSecretSize);

        free(ptDHState->pbySharedSecret);
        ptDHState->pbySharedSecret = NULL;
        ptDHState->dwSharedSecretSize = 0;

        ret = 1;
    } while (0);

    return ret;
}

static int SecretSkin_dh_ctrl(EVP_PKEY_CTX *ctx, int type, int p1, void *p2)
{
    (void)ctx;
    (void)type;
    (void)p1;
    (void)p2;

    return 1;
}

int SecretSkin_dh_bn_mod_exp(const DH *dh, BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *m_ctx)
{
    (void)dh;
    return BN_mod_exp_mont(r, a, p, m, ctx, m_ctx);
}

void SecretSkin_dh_finish(EVP_PKEY_CTX *ctx)
{
    TDHInfo*    ptDHInfo = (TDHInfo *)EVP_PKEY_CTX_get_data(ctx);
    if(ptDHInfo != NULL) {
        VMF_DH_Release(ptDHInfo->ptHandle);
        free(ptDHInfo);
        EVP_PKEY_CTX_set_data(ctx, NULL);
    }
}

EVP_PKEY_METHOD* SecretSkin_load_dh_md()
{
    if(SecretSkin_dh_md == NULL) {
        SecretSkin_dh_md = EVP_PKEY_meth_new(EVP_PKEY_DH, 0/*DH_FLAG_FIPS_METHOD*/);
    }
    return Loading_SecretSkin_dh_md();
}

void SecretSkin_free_dh_md()
{
    EVP_PKEY_meth_free(SecretSkin_dh_md);
}

EVP_PKEY_METHOD* Loading_SecretSkin_dh_md()
{
    EVP_PKEY_meth_set_init(SecretSkin_dh_md, SecretSkin_dh_init);
    EVP_PKEY_meth_set_keygen(SecretSkin_dh_md, NULL, SecretSkin_dh_generate_key);
    EVP_PKEY_meth_set_derive(SecretSkin_dh_md, NULL, SecretSkin_dh_compute_key);
    //EVP_PKEY_meth_set_sign(SecretSkin_dh_md, NULL, SecretSkin_dh_sign);
    //EVP_PKEY_meth_set_verify(SecretSkin_dh_md, NULL, SecretSkin_dh_verify);
    EVP_PKEY_meth_set_ctrl(SecretSkin_dh_md, SecretSkin_dh_ctrl, NULL);
    EVP_PKEY_meth_set_cleanup(SecretSkin_dh_md, SecretSkin_dh_finish);

    return SecretSkin_dh_md;
}
