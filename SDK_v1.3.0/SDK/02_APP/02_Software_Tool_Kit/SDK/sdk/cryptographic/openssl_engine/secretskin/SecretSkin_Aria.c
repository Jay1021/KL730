#include <string.h>
#include <stdio.h>
#include "SecretSkin_Aria.h"

#define CUSTOM_FLAGS    (EVP_CIPH_FLAG_DEFAULT_ASN1 \
                | EVP_CIPH_CUSTOM_IV | EVP_CIPH_FLAG_CUSTOM_CIPHER \
                | EVP_CIPH_ALWAYS_CALL_INIT | EVP_CIPH_CTRL_INIT \
                | EVP_CIPH_CUSTOM_COPY | EVP_CIPH_CUSTOM_IV_LENGTH)

#define ARIA_GCM_FLAGS   (EVP_CIPH_FLAG_DEFAULT_ASN1 \
                | EVP_CIPH_CUSTOM_IV | EVP_CIPH_FLAG_CUSTOM_CIPHER \
                | EVP_CIPH_ALWAYS_CALL_INIT | EVP_CIPH_CTRL_INIT \
                | EVP_CIPH_CUSTOM_COPY |EVP_CIPH_FLAG_AEAD_CIPHER \
                | EVP_CIPH_GCM_MODE)

EVP_CIPHER *SecretSkin_aria_128_ecb = NULL;
EVP_CIPHER *SecretSkin_aria_128_cbc = NULL;
EVP_CIPHER *SecretSkin_aria_128_ctr = NULL;
EVP_CIPHER *SecretSkin_aria_128_ccm = NULL;
EVP_CIPHER *SecretSkin_aria_128_gcm = NULL;

EVP_CIPHER *SecretSkin_aria_192_ecb = NULL;
EVP_CIPHER *SecretSkin_aria_192_cbc = NULL;
EVP_CIPHER *SecretSkin_aria_192_ctr = NULL;
EVP_CIPHER *SecretSkin_aria_192_ccm = NULL;
EVP_CIPHER *SecretSkin_aria_192_gcm = NULL;

EVP_CIPHER *SecretSkin_aria_256_ecb = NULL;
EVP_CIPHER *SecretSkin_aria_256_cbc = NULL;
EVP_CIPHER *SecretSkin_aria_256_ctr = NULL;
EVP_CIPHER *SecretSkin_aria_256_ccm = NULL;
EVP_CIPHER *SecretSkin_aria_256_gcm = NULL;

int SecretSkin_aria_init_key(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv, int enc)
{
    VMF_DCE_INITOPT_T   InitOpt;
    TCipherInfo*        ptCipherInfo = NULL;
    unsigned long   ulCipherMode = EVP_CIPHER_CTX_mode(ctx);

    ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if(ptCipherInfo == NULL) {
        ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
        EVP_CIPHER_CTX_set_cipher_data(ctx, ptCipherInfo);
    }

    memset(&InitOpt, 0, sizeof(InitOpt));
    InitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_ARIA;
    InitOpt.pbyKey = sfzutf_discard_const(key);
    InitOpt.dwKeylen = EVP_CIPHER_CTX_key_length(ctx);
    InitOpt.pbyIV = sfzutf_discard_const(iv);
    InitOpt.dwIVlen = EVP_CIPHER_CTX_iv_length(ctx);
    InitOpt.dwBlockSize = EVP_CIPHER_CTX_block_size(ctx);

    if (enc) {
        InitOpt.eOpMode = VMF_DCE_OP_ENCRYPT;
    } else {
        InitOpt.eOpMode = VMF_DCE_OP_DECRYPT;
    }
    if (ulCipherMode == EVP_CIPH_ECB_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_ECB;
    } else if (ulCipherMode == EVP_CIPH_CBC_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_CBC;
    } else if (ulCipherMode == EVP_CIPH_CTR_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_CTR;
    } else if (ulCipherMode == EVP_CIPH_CCM_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_CCM;
        InitOpt.dwTagSize = ptCipherInfo->Context.tCCM.M;

        if (ptCipherInfo->Context.tCCM.L != 0)
            InitOpt.dwIVlen = 15 - ptCipherInfo->Context.tCCM.L;
        else
            ptCipherInfo->Context.tCCM.L = 15 - InitOpt.dwIVlen;

        if (InitOpt.dwTagSize == 0) {
            printf("[%s:%s:%u] CCM tag length is not set\n", __func__, __FILE__, __LINE__);
            return 0;
        }
    } else if (ulCipherMode == EVP_CIPH_GCM_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_GCM;
        InitOpt.dwTagSize = ptCipherInfo->Context.tGCM.taglen;
        InitOpt.dwIVlen = ptCipherInfo->Context.tGCM.ivlen;
    }

    ptCipherInfo->ptHandle = VMF_DCE_Init(&InitOpt);
    if (ptCipherInfo->ptHandle == NULL) {
        printf("[%s:%s:%u] SecretSkin_des_init_key fail\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    EVP_CIPHER_CTX_set_num(ctx, 0);
    return 1;
}

int SecretSkin_aria_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_STATE_T     tDCEState;
    TCipherInfo*        ptCipherInfo = NULL;
    size_t              dwOutlen = inl;

    if (inl <= 0) {
        return 0;
    }

    ptCipherInfo    = (TCipherInfo *)(EVP_CIPHER_CTX_get_cipher_data(ctx));
    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &dwOutlen;

    if (0 != VMF_DCE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return -1;
    }

    // Return dst data size when using EVP_CIPH_FLAG_CUSTOM_CIPHER flag.
    return (int)(*tDCEState.pdwDstDataSize);
}

int SecretSkin_aria_gcm_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    size_t              dwOutlen = len;
    size_t              dwTagSize = 0;
#ifdef GCM_CCM_TIME_CALCULATION_ENABLE
    struct timeval start_time, end_time;
    int iTimeUse = 0;
#endif
    TCipherInfo* ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if(!out) {
        if(!in) {
            ptCipherInfo->Context.tGCM.len_set = 1;
            return len;
        }
        if(!ptCipherInfo->Context.tGCM.len_set && len)
            return 0;

        ptCipherInfo->Context.tGCM.pbyAadData = calloc(1, len);
        memcpy(ptCipherInfo->Context.tGCM.pbyAadData, in, len);
        ptCipherInfo->Context.tGCM.aad_len = len;
        return len;
    }

    if(out && (!in)) {
        /* EVP_*Final() doesn't return any data */
        return 0;
    }

    if (!EVP_CIPHER_CTX_encrypting(ctx) && !ptCipherInfo->Context.tGCM.taglen)
        return -1;

    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = len;
    tDCEState.pdwDstDataSize = &dwOutlen;
    tDCEState.pbyTagData = ptCipherInfo->Context.tGCM.tag;
    dwTagSize = sizeof(ptCipherInfo->Context.tGCM.tag);
    tDCEState.pdwTagDataSize = &dwTagSize;
    tDCEState.pbyAadData = ptCipherInfo->Context.tGCM.pbyAadData;
    tDCEState.dwAadDataSize = ptCipherInfo->Context.tGCM.aad_len;

    if(ptCipherInfo->Context.tGCM.ivlen == 0) {
        size_t IVdataSize = 16;
        ptCipherInfo->Context.tGCM.ivlen = IVdataSize;
        ptCipherInfo->Context.tGCM.iv = calloc(1, ptCipherInfo->Context.tGCM.ivlen);
        tDCEState.pdwIVDataSize = (size_t*)&ptCipherInfo->Context.tGCM.ivlen;
        tDCEState.pbyIVData = ptCipherInfo->Context.tGCM.iv;
    }
    
    if (0 != VMF_DCE_AE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return -1;
    }

    ptCipherInfo->Context.tGCM.taglen = dwTagSize;
    return (int)(*tDCEState.pdwDstDataSize);
}

int SecretSkin_aria_ccm_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_STATE_T     tDCEState;
    size_t              dwOutlen = inl;
    size_t              dwTagSize = 0;
    TCipherInfo*        ptCipherInfo = NULL;

    ptCipherInfo    = (TCipherInfo *)(EVP_CIPHER_CTX_get_cipher_data(ctx));
    if (ptCipherInfo == NULL) {
        return -1;
    }

    if(!out) {
        if(!in) {
            ptCipherInfo->Context.tCCM.len_set = 1;
            return inl;
        }
        if(!ptCipherInfo->Context.tCCM.len_set && inl)
            return 0;

        ptCipherInfo->Context.tCCM.pbyAadData = calloc(1, inl);
        memcpy(ptCipherInfo->Context.tCCM.pbyAadData, in, inl);
        ptCipherInfo->Context.tCCM.aad_len = inl;
        return inl;
    }

    if(out && (!in)) {
        /* EVP_*Final() doesn't return any data */
        return 0;
    }

    if (!EVP_CIPHER_CTX_encrypting(ctx) && !ptCipherInfo->Context.tCCM.tag_set)
        return -1;

    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &dwOutlen;
    tDCEState.pbyTagData = ptCipherInfo->Context.tCCM.ccm.cmac.c;
    dwTagSize = sizeof(ptCipherInfo->Context.tCCM.ccm.cmac.c);
    tDCEState.pdwTagDataSize = &dwTagSize;
    tDCEState.pbyAadData = ptCipherInfo->Context.tCCM.pbyAadData;
    tDCEState.dwAadDataSize = ptCipherInfo->Context.tCCM.aad_len;

    if (0 != VMF_DCE_AE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return -1;
    }

    if(EVP_CIPHER_CTX_encrypting(ctx)) {
        ptCipherInfo->Context.tCCM.tag_set = 1;
        ptCipherInfo->Context.tCCM.M = dwTagSize;
    } else {
        ptCipherInfo->Context.tCCM.iv_set = 0;
        ptCipherInfo->Context.tCCM.tag_set = 0;
        ptCipherInfo->Context.tCCM.len_set = 0;
    }

    ptCipherInfo->Context.tCCM.M = dwTagSize;
    return (int)(*tDCEState.pdwDstDataSize);
}

static int SecretSkin_aria_gcm_ctrl(EVP_CIPHER_CTX *c, int type, int arg, void *ptr)
{
    TCipherInfo* ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(c);

    if(ptCipherInfo == NULL) {
        ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
        EVP_CIPHER_CTX_set_cipher_data(c, ptCipherInfo);
    }

    EVP_GCM_CTX *gctx = (EVP_GCM_CTX *)&ptCipherInfo->Context.tGCM;

    switch (type) {
    case EVP_CTRL_INIT:
        gctx->key_set = 0;
        gctx->iv_set = 0;
        gctx->ivlen = EVP_CIPHER_iv_length(EVP_CIPHER_CTX_cipher(c));
        gctx->iv = EVP_CIPHER_CTX_iv_noconst(c);
        gctx->taglen = -1;
        gctx->iv_gen = 0;
        gctx->tls_aad_len = -1;
        return 1;

    case EVP_CTRL_GET_IVLEN:
        *(int *)ptr = gctx->ivlen;
        return 1;

    case EVP_CTRL_AEAD_SET_IVLEN:
        if (arg <= 0)
            return 0;
        /* Allocate memory for IV if needed */
        if ((arg > EVP_MAX_IV_LENGTH) && (arg > gctx->ivlen)) {
            if (gctx->iv != EVP_CIPHER_CTX_iv_noconst(c))
                OPENSSL_free(gctx->iv);
            if ((gctx->iv = OPENSSL_malloc(arg)) == NULL) {
                EVPerr(EVP_F_AES_GCM_CTRL, ERR_R_MALLOC_FAILURE);
                return 0;
            }
        }
        gctx->ivlen = arg;
        return 1;

    case EVP_CTRL_AEAD_SET_TAG:
        if (arg <= 0 || arg > 16 || EVP_CIPHER_CTX_encrypting(c))
            return 0;
        memcpy(EVP_CIPHER_CTX_buf_noconst(c), ptr, arg);
        gctx->taglen = arg;
        return 1;

    case EVP_CTRL_AEAD_GET_TAG:
        if (arg <= 0 || arg > 16 || !EVP_CIPHER_CTX_encrypting(c) || gctx->taglen < 0)
            return 0;
        memcpy(ptr, EVP_CIPHER_CTX_buf_noconst(c), arg);
        return 1;

    case EVP_CTRL_GCM_SET_IV_FIXED:
        /* Special case: -1 length restores whole IV */
        if (arg == -1) {
            memcpy(gctx->iv, ptr, gctx->ivlen);
            gctx->iv_gen = 1;
            return 1;
        }
        /*
         * Fixed field must be at least 4 bytes and invocation field at least
         * 8.
         */
        if ((arg < 4) || (gctx->ivlen - arg) < 8)
            return 0;
        if (arg)
            memcpy(gctx->iv, ptr, arg);
        if (EVP_CIPHER_CTX_encrypting(c) && RAND_bytes(gctx->iv + arg, gctx->ivlen - arg) <= 0)
            return 0;
        gctx->iv_gen = 1;
        return 1;
#if 0
    case EVP_CTRL_GCM_IV_GEN:
        if (gctx->iv_gen == 0 || gctx->key_set == 0)
            return 0;
        CRYPTO_gcm128_setiv(&gctx->gcm, gctx->iv, gctx->ivlen);
        if (arg <= 0 || arg > gctx->ivlen)
            arg = gctx->ivlen;
        memcpy(ptr, gctx->iv + gctx->ivlen - arg, arg);
        /*
         * Invocation field will be at least 8 bytes in size and so no need
         * to check wrap around or increment more than last 8 bytes.
         */
        ctr64_inc(gctx->iv + gctx->ivlen - 8);
        gctx->iv_set = 1;
        return 1;

    case EVP_CTRL_GCM_SET_IV_INV:
        if (gctx->iv_gen == 0 || gctx->key_set == 0 || EVP_CIPHER_CTX_encrypting(c))
            return 0;
        memcpy(gctx->iv + gctx->ivlen - arg, ptr, arg);
        CRYPTO_gcm128_setiv(&gctx->gcm, gctx->iv, gctx->ivlen);
        gctx->iv_set = 1;
        return 1;
#endif
    case EVP_CTRL_AEAD_TLS1_AAD:
        /* Save the AAD for later use */
        if (arg != EVP_AEAD_TLS1_AAD_LEN)
            return 0;
        memcpy(EVP_CIPHER_CTX_buf_noconst(c), ptr, arg);
        gctx->tls_aad_len = arg;
        {
            unsigned int len = EVP_CIPHER_CTX_buf_noconst(c)[arg - 2] << 8 | EVP_CIPHER_CTX_buf_noconst(c)[arg - 1];
            /* Correct length for explicit IV */
            if (len < EVP_GCM_TLS_EXPLICIT_IV_LEN)
                return 0;
            len -= EVP_GCM_TLS_EXPLICIT_IV_LEN;
            /* If decrypting correct for tag too */
            if (!EVP_CIPHER_CTX_encrypting(c)) {
                if (len < EVP_GCM_TLS_TAG_LEN)
                    return 0;
                len -= EVP_GCM_TLS_TAG_LEN;
            }
            EVP_CIPHER_CTX_buf_noconst(c)[arg - 2] = len >> 8;
            EVP_CIPHER_CTX_buf_noconst(c)[arg - 1] = len & 0xff;
        }
        /* Extra padding: tag appended to record */
        return EVP_GCM_TLS_TAG_LEN;

    case EVP_CTRL_COPY: {
        EVP_CIPHER_CTX *out = ptr;
        EVP_GCM_CTX *gctx_out = (EVP_GCM_CTX *)(EVP_CIPHER_CTX_get_cipher_data(out));
        if (gctx->gcm.key) {
            if (gctx->gcm.key != &gctx->ks)
                return 0;
            gctx_out->gcm.key = &gctx_out->ks;
        }
        if (gctx->iv == EVP_CIPHER_CTX_iv_noconst(c))
            gctx_out->iv = EVP_CIPHER_CTX_iv_noconst(out);
        else {
            if ((gctx_out->iv = OPENSSL_malloc(gctx->ivlen)) == NULL) {
                EVPerr(EVP_F_AES_GCM_CTRL, ERR_R_MALLOC_FAILURE);
                return 0;
            }
            memcpy(gctx_out->iv, gctx->iv, gctx->ivlen);
        }
        return 1;
    }

    default:
        return -1;
    }
}

int SecretSkin_aria_ccm_ctrl(EVP_CIPHER_CTX *c, int type, int arg, void *ptr)
{
    TCipherInfo* ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(c);

    if(ptCipherInfo == NULL) {
        ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
        EVP_CIPHER_CTX_set_cipher_data(c, ptCipherInfo);
    }

    EVP_CCM_CTX *cctx = (EVP_CCM_CTX *)&ptCipherInfo->Context.tCCM;

    switch (type) {
    case EVP_CTRL_INIT:
        cctx->key_set = 0;
        cctx->iv_set = 0;
        cctx->L = 3;
        cctx->M = 12;
        cctx->tag_set = 0;
        cctx->len_set = 0;
        cctx->tls_aad_len = -1;
        return 1;
    case EVP_CTRL_GET_IVLEN:
        *(int *)ptr = 15 - cctx->L;
        return 1;
    case EVP_CTRL_AEAD_TLS1_AAD:
        /* Save the AAD for later use */
        if (arg != EVP_AEAD_TLS1_AAD_LEN)
            return 0;
        memcpy(EVP_CIPHER_CTX_buf_noconst(c), ptr, arg);
        cctx->tls_aad_len = arg;
        {
            uint16_t len =
                EVP_CIPHER_CTX_buf_noconst(c)[arg - 2] << 8
                | EVP_CIPHER_CTX_buf_noconst(c)[arg - 1];
            /* Correct length for explicit IV */
            if (len < EVP_CCM_TLS_EXPLICIT_IV_LEN)
                return 0;
            len -= EVP_CCM_TLS_EXPLICIT_IV_LEN;
            /* If decrypting correct for tag too */
            if (!EVP_CIPHER_CTX_encrypting(c)) {
                if (len < cctx->M)
                    return 0;
                len -= cctx->M;
            }
            EVP_CIPHER_CTX_buf_noconst(c)[arg - 2] = len >> 8;
            EVP_CIPHER_CTX_buf_noconst(c)[arg - 1] = len & 0xff;
        }
        /* Extra padding: tag appended to record */
        return cctx->M;
    case EVP_CTRL_CCM_SET_IV_FIXED:
        /* Sanity check length */
        if (arg != EVP_CCM_TLS_FIXED_IV_LEN)
            return 0;
        /* Just copy to first part of IV */
        memcpy(EVP_CIPHER_CTX_iv_noconst(c), ptr, arg);
        return 1;

    case EVP_CTRL_AEAD_SET_IVLEN:
        arg = 15 - arg;
    /* fall thru */
    case EVP_CTRL_CCM_SET_L:
        if (arg < 2 || arg > 8)
            return 0;
        cctx->L = arg;
        return 1;

    case EVP_CTRL_AEAD_SET_TAG:
        if ((arg & 1) || arg < 4 || arg > 16)
            return 0;
        if (EVP_CIPHER_CTX_encrypting(c) && ptr)
            return 0;
        if (ptr) {
            cctx->tag_set = 1;
#if 0
            memcpy(EVP_CIPHER_CTX_buf_noconst(c), ptr, arg);
#else
            memcpy(cctx->ccm.cmac.c, ptr, arg);
#endif
        }
        cctx->M = arg;
        return 1;

    case EVP_CTRL_AEAD_GET_TAG:
        if (!EVP_CIPHER_CTX_encrypting(c) || !cctx->tag_set)
            return 0;
#if 0
        if (!CRYPTO_ccm128_tag(&cctx->ccm, ptr, (size_t)arg))
            return 0;
#else
        memcpy(ptr, cctx->ccm.cmac.c, arg);
#endif
        cctx->tag_set = 0;
        cctx->iv_set = 0;
        cctx->len_set = 0;
        return 1;
    /*
    case EVP_CTRL_COPY:
        {
            EVP_CIPHER_CTX *out = ptr;
            EVP_CCM_CTX *cctx_out =  (EVP_CCM_CTX *)(EVP_CIPHER_CTX_get_cipher_data(out));
            if (cctx->ccm.key) {
                if (cctx->ccm.key != &cctx->ks)
                    return 0;
                cctx_out->ccm.key = &cctx_out->ks;
            }
            return 1;
        }
    */
    default:
        return -1;
    }
}

int SecretSkin_aria_cleanup(EVP_CIPHER_CTX *ctx)
{
    TCipherInfo*        ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if (ptCipherInfo != NULL) {
        VMF_DCE_Release(ptCipherInfo->ptHandle);
        free(ptCipherInfo);
        EVP_CIPHER_CTX_set_cipher_data(ctx, NULL);
    }

    return 1;
}

void SecretSkin_load_aria_cipher()
{
    Loading_SecretSkin_aria_128_ecb();
    Loading_SecretSkin_aria_128_cbc();
    Loading_SecretSkin_aria_128_ctr();
    Loading_SecretSkin_aria_128_ccm();
    Loading_SecretSkin_aria_128_gcm();
    Loading_SecretSkin_aria_192_ecb();
    Loading_SecretSkin_aria_192_cbc();
    Loading_SecretSkin_aria_192_ctr();
    Loading_SecretSkin_aria_192_ccm();
    Loading_SecretSkin_aria_192_gcm();
    Loading_SecretSkin_aria_256_ecb();
    Loading_SecretSkin_aria_256_cbc();
    Loading_SecretSkin_aria_256_ctr();
    Loading_SecretSkin_aria_256_ccm();
    Loading_SecretSkin_aria_256_gcm();
}

void SecretSkin_free_aria_cipher()
{
    EVP_CIPHER_meth_free(SecretSkin_aria_128_ecb);
    EVP_CIPHER_meth_free(SecretSkin_aria_128_cbc);
    EVP_CIPHER_meth_free(SecretSkin_aria_128_ctr);
    EVP_CIPHER_meth_free(SecretSkin_aria_128_ccm);
    EVP_CIPHER_meth_free(SecretSkin_aria_128_gcm);
    EVP_CIPHER_meth_free(SecretSkin_aria_192_ecb);
    EVP_CIPHER_meth_free(SecretSkin_aria_192_cbc);
    EVP_CIPHER_meth_free(SecretSkin_aria_192_ctr);
    EVP_CIPHER_meth_free(SecretSkin_aria_192_ccm);
    EVP_CIPHER_meth_free(SecretSkin_aria_192_gcm);
    EVP_CIPHER_meth_free(SecretSkin_aria_256_ecb);
    EVP_CIPHER_meth_free(SecretSkin_aria_256_cbc);
    EVP_CIPHER_meth_free(SecretSkin_aria_256_ctr);
    EVP_CIPHER_meth_free(SecretSkin_aria_256_ccm);
    EVP_CIPHER_meth_free(SecretSkin_aria_256_gcm);
}

void Loading_SecretSkin_aria_128_ecb()
{
    if(SecretSkin_aria_128_ecb == NULL
       && ((SecretSkin_aria_128_ecb = EVP_CIPHER_meth_new(NID_aria_128_ecb, SS_ARIA_BLOCK_SIZE, 16)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_128_ecb, 0)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_128_ecb, 0 | EVP_CIPH_ECB_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_128_ecb, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_128_ecb, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_128_ecb, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_128_ecb, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_128_ecb, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_128_ecb, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_128_ecb failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_128_ecb);
        SecretSkin_aria_128_ecb = NULL;
    }
}

void Loading_SecretSkin_aria_128_cbc()
{
    if(SecretSkin_aria_128_cbc == NULL
       && ((SecretSkin_aria_128_cbc = EVP_CIPHER_meth_new(NID_aria_128_cbc, SS_ARIA_BLOCK_SIZE, 16)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_128_cbc, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_128_cbc, 0 | EVP_CIPH_CBC_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_128_cbc, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_128_cbc, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_128_cbc, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_128_cbc, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_128_cbc, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_128_cbc, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_128_cbc failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_128_cbc);
        SecretSkin_aria_128_cbc = NULL;
    }
}

void Loading_SecretSkin_aria_128_ctr()
{
    if(SecretSkin_aria_128_ctr == NULL
       && ((SecretSkin_aria_128_ctr = EVP_CIPHER_meth_new(NID_aria_128_ctr, 1, 16)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_128_ctr, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_128_ctr, 0 | EVP_CIPH_CTR_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_128_ctr, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_128_ctr, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_128_ctr, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_128_ctr, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_128_ctr, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_128_ctr, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_128_ctr failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_128_ctr);
        SecretSkin_aria_128_ctr = NULL;
    }
}

void Loading_SecretSkin_aria_128_ccm()
{
    if (SecretSkin_aria_128_ccm == NULL
        && ((SecretSkin_aria_128_ccm = EVP_CIPHER_meth_new(NID_aria_128_ccm, 1 /* block size */, 16 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_128_ccm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_128_ccm, EVP_CIPH_FLAG_AEAD_CIPHER | CUSTOM_FLAGS | EVP_CIPH_CCM_MODE)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_128_ccm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_128_ccm, SecretSkin_aria_ccm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_128_ccm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_128_ccm, 0)
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_128_ccm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_128_ccm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_128_ccm, SecretSkin_aria_ccm_ctrl))) {
        printf("Loading_SecretSkin_aria_128_ccm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_128_ccm);
        SecretSkin_aria_128_ccm = NULL;
    }
}

void Loading_SecretSkin_aria_128_gcm()
{
    if (SecretSkin_aria_128_gcm == NULL
        && ((SecretSkin_aria_128_gcm = EVP_CIPHER_meth_new(NID_aria_128_gcm, 1 /* block size */, 16 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_128_gcm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_128_gcm, ARIA_GCM_FLAGS)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_128_gcm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_128_gcm, SecretSkin_aria_gcm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_128_gcm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_128_gcm,  EVP_CIPHER_impl_ctx_size(EVP_aria_128_gcm()))
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_128_gcm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_128_gcm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_128_gcm, SecretSkin_aria_gcm_ctrl))) {
        printf("Loading_SecretSkin_aria_128_gcm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_128_gcm);
        SecretSkin_aria_128_gcm = NULL;
    }
}

void Loading_SecretSkin_aria_192_ecb()
{
    if(SecretSkin_aria_192_ecb == NULL
       && ((SecretSkin_aria_192_ecb = EVP_CIPHER_meth_new(NID_aria_192_ecb, SS_ARIA_BLOCK_SIZE, 24)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_192_ecb, 0)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_192_ecb, 0 | EVP_CIPH_ECB_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_192_ecb, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_192_ecb, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_192_ecb, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_192_ecb, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_192_ecb, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_192_ecb, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_192_ecb failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_192_ecb);
        SecretSkin_aria_192_ecb = NULL;
    }
}

void Loading_SecretSkin_aria_192_cbc()
{
    if(SecretSkin_aria_192_cbc == NULL
       && ((SecretSkin_aria_192_cbc = EVP_CIPHER_meth_new(NID_aria_192_cbc, SS_ARIA_BLOCK_SIZE, 24)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_192_cbc, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_192_cbc, 0 | EVP_CIPH_CBC_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_192_cbc, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_192_cbc, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_192_cbc, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_192_cbc, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_192_cbc, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_192_cbc, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_192_cbc failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_192_cbc);
        SecretSkin_aria_192_cbc = NULL;
    }
}

void Loading_SecretSkin_aria_192_ctr()
{
    if(SecretSkin_aria_192_ctr == NULL
       && ((SecretSkin_aria_192_ctr = EVP_CIPHER_meth_new(NID_aria_192_ctr, 1, 24)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_192_ctr, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_192_ctr, 0 | EVP_CIPH_CTR_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_192_ctr, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_192_ctr, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_192_ctr, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_192_ctr, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_192_ctr, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_192_ctr, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_192_ctr failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_192_ctr);
        SecretSkin_aria_192_ctr = NULL;
    }
}

void Loading_SecretSkin_aria_192_ccm()
{
    if (SecretSkin_aria_192_ccm == NULL
        && ((SecretSkin_aria_192_ccm = EVP_CIPHER_meth_new(NID_aria_192_ccm, 1 /* block size */, 24 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_192_ccm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_192_ccm, EVP_CIPH_FLAG_AEAD_CIPHER | CUSTOM_FLAGS | EVP_CIPH_CCM_MODE)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_192_ccm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_192_ccm, SecretSkin_aria_ccm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_192_ccm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_192_ccm, 0)
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_192_ccm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_192_ccm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_192_ccm, SecretSkin_aria_ccm_ctrl))) {
        printf("Loading_SecretSkin_aria_192_ccm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_192_ccm);
        SecretSkin_aria_192_ccm = NULL;
    }
}

void Loading_SecretSkin_aria_192_gcm()
{
    if (SecretSkin_aria_192_gcm == NULL
        && ((SecretSkin_aria_192_gcm = EVP_CIPHER_meth_new(NID_aria_192_gcm, 1 /* block size */, 24 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_192_gcm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_192_gcm, ARIA_GCM_FLAGS)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_192_gcm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_192_gcm, SecretSkin_aria_gcm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_192_gcm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_192_gcm,  EVP_CIPHER_impl_ctx_size(EVP_aria_192_gcm()))
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_192_gcm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_192_gcm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_192_gcm, SecretSkin_aria_gcm_ctrl))) {
        printf("Loading_SecretSkin_aria_192_gcm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_192_gcm);
        SecretSkin_aria_192_gcm = NULL;
    }
}

void Loading_SecretSkin_aria_256_ecb()
{
    if(SecretSkin_aria_256_ecb == NULL
       && ((SecretSkin_aria_256_ecb = EVP_CIPHER_meth_new(NID_aria_256_ecb, SS_ARIA_BLOCK_SIZE, 32)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_256_ecb, 0)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_256_ecb, 0 | EVP_CIPH_ECB_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_256_ecb, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_256_ecb, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_256_ecb, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_256_ecb, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_256_ecb, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_256_ecb, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_256_ecb failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_256_ecb);
        SecretSkin_aria_256_ecb = NULL;
    }
}

void Loading_SecretSkin_aria_256_cbc()
{
    if(SecretSkin_aria_256_cbc == NULL
       && ((SecretSkin_aria_256_cbc = EVP_CIPHER_meth_new(NID_aria_256_cbc, SS_ARIA_BLOCK_SIZE, 32)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_256_cbc, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_256_cbc, 0 | EVP_CIPH_CBC_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_256_cbc, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_256_cbc, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_256_cbc, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_256_cbc, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_256_cbc, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_256_cbc, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_256_cbc failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_256_cbc);
        SecretSkin_aria_256_cbc = NULL;
    }
}

void Loading_SecretSkin_aria_256_ctr()
{
    if(SecretSkin_aria_256_ctr == NULL
       && ((SecretSkin_aria_256_ctr = EVP_CIPHER_meth_new(NID_aria_256_ctr, 1, 32)) == NULL
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_256_ctr, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_256_ctr, 0 | EVP_CIPH_CTR_MODE)
           || !EVP_CIPHER_meth_set_init(SecretSkin_aria_256_ctr, SecretSkin_aria_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_256_ctr, SecretSkin_aria_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_256_ctr, SecretSkin_aria_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_256_ctr, 0)
           || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_256_ctr, EVP_CIPHER_set_asn1_iv)
           || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_256_ctr, EVP_CIPHER_get_asn1_iv))) {
        printf("Loading_SecretSkin_aria_256_ctr failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_256_ctr);
        SecretSkin_aria_256_ctr = NULL;
    }
}

void Loading_SecretSkin_aria_256_ccm()
{
    if (SecretSkin_aria_256_ccm == NULL
        && ((SecretSkin_aria_256_ccm = EVP_CIPHER_meth_new(NID_aria_256_ccm, 1 /* block size */, 32 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_256_ccm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_256_ccm, EVP_CIPH_FLAG_AEAD_CIPHER | CUSTOM_FLAGS | EVP_CIPH_CCM_MODE)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_256_ccm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_256_ccm, SecretSkin_aria_ccm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_256_ccm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_256_ccm, 0)
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_256_ccm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_256_ccm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_256_ccm, SecretSkin_aria_ccm_ctrl))) {
        printf("Loading_SecretSkin_aria_256_ccm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_256_ccm);
        SecretSkin_aria_256_ccm = NULL;
    }
}

void Loading_SecretSkin_aria_256_gcm()
{
    if (SecretSkin_aria_256_gcm == NULL
        && ((SecretSkin_aria_256_gcm = EVP_CIPHER_meth_new(NID_aria_256_gcm, 1 /* block size */, 32 /* key len */)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_aria_256_gcm, 12)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_aria_256_gcm, ARIA_GCM_FLAGS)
            || !EVP_CIPHER_meth_set_init(SecretSkin_aria_256_gcm, SecretSkin_aria_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_aria_256_gcm, SecretSkin_aria_gcm_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_aria_256_gcm, SecretSkin_aria_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_aria_256_gcm,  EVP_CIPHER_impl_ctx_size(EVP_aria_256_gcm()))
            || !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_aria_256_gcm, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_aria_256_gcm, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_aria_256_gcm, SecretSkin_aria_gcm_ctrl))) {
        printf("Loading_SecretSkin_aria_256_gcm failed\n");
        EVP_CIPHER_meth_free(SecretSkin_aria_256_gcm);
        SecretSkin_aria_256_gcm = NULL;
    }
}

