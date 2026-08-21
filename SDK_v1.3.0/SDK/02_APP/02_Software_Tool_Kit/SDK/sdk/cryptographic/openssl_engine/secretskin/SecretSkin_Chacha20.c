#include <string.h>
#include <stdio.h>
#include "SecretSkin_Chacha20.h"

#define VAL_TEST_MAX_BUFLEN         512 /** Maximum general buffer length. */
#define NO_TLS_PAYLOAD_LENGTH ((size_t)-1)

EVP_CIPHER *SecretSkin_chacha_20 = NULL;
EVP_CIPHER *SecretSkin_chacha_20_poly1305 = NULL;

int SecretSkin_chacha_20_init_key(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv, int enc)
{
    VMF_DCE_INITOPT_T   tInitOpt;
    TCipherInfo *ptCipherInfo = NULL;
    int ok = 0;

    memset(&tInitOpt, 0, sizeof(VMF_DCE_INITOPT_T));

    do {
        if(unlikely ( (ctx == NULL) || (key == NULL) || (iv == NULL) ) ) {
            printf("%s(): Input error!\n", __func__);
            break;
        }

        ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

        if(ptCipherInfo == NULL) {
            ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
            if(unlikely ( ptCipherInfo == NULL ) ) {
                printf("%s(): Out of memory!\n", __func__);
                break;
            }
            EVP_CIPHER_CTX_set_cipher_data(ctx, ptCipherInfo);
        }

        tInitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_CHACHA20;
        tInitOpt.eMode= VMF_SYM_MODE_CIPHER_CHACHA20_ENC;
        tInitOpt.pbyKey = sfzutf_discard_const(key);
        tInitOpt.dwKeylen = EVP_CIPHER_CTX_key_length(ctx);
        tInitOpt.pbyIV = sfzutf_discard_const(iv);
        tInitOpt.dwIVlen = EVP_CIPHER_CTX_iv_length(ctx);
        tInitOpt.dwNoncelen = 12;
        tInitOpt.dwBlockSize = EVP_CIPHER_CTX_block_size(ctx);
        tInitOpt.eOpMode = enc ? VMF_DCE_OP_ENCRYPT : VMF_DCE_OP_DECRYPT;

        ptCipherInfo->ptHandle = VMF_DCE_Init(&tInitOpt);
        if(ptCipherInfo->ptHandle == NULL) {
            printf("%s(): SecretSkin_chacha_20_init_key failed!\n", __func__);
            break;
        }

    //if(EVP_CIPHER_CTX_get_cipher_data(ctx) == NULL)
    //ptChachaCtx = (EVP_CHACHA_KEY *)EVP_CIPHER_CTX_get_cipher_data(ctx);
    //ptChachaCtx->ptDCEHandle = ptHandle;
    //EVP_CIPHER_CTX_set_cipher_data(ctx, ptHandle);

        EVP_CIPHER_CTX_set_num(ctx, 0);

        ok = 1;
    }while (0);

    return ok;
}

int SecretSkin_chacha_20_poly1305_init_key(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv, int enc)
{
    (void)enc;
    TCipherInfo *ptCipherInfo = NULL;
    VMF_DCE_INITOPT_T   tInitOpt;
    int ok = 0;

    memset(&tInitOpt, 0, sizeof(VMF_DCE_INITOPT_T));

    do {
        if(unlikely ( (ctx == NULL) || (key == NULL) ) ) {
            printf("%s(): Input error!\n", __func__);
            break;
        }

        ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

        if(ptCipherInfo == NULL) {
            ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
            if(unlikely ( ptCipherInfo == NULL ) ) {
                printf("%s(): Out of memory!\n", __func__);
                break;
            }
            EVP_CIPHER_CTX_set_cipher_data(ctx, ptCipherInfo);
        }

        // DCE part
        tInitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_CHACHA20;
        tInitOpt.eMode= VMF_SYM_MODE_CIPHER_CHACHA20_AEAD;
        tInitOpt.pbyKey = sfzutf_discard_const(key);
        tInitOpt.dwKeylen = EVP_CIPHER_CTX_key_length(ctx);
        tInitOpt.pbyIV = sfzutf_discard_const(iv);
        tInitOpt.dwIVlen = CHACHA20_POLY1305_MAX_IVLEN;
        tInitOpt.dwBlockSize = EVP_CIPHER_CTX_block_size(ctx);
        tInitOpt.dwTagSize = CHACHA20_POLY1305_TAG_LENGTH;
        tInitOpt.eOpMode = enc ? VMF_DCE_OP_ENCRYPT : VMF_DCE_OP_DECRYPT;

        ptCipherInfo->ptHandle = VMF_DCE_Init(&tInitOpt);
        if(ptCipherInfo->ptHandle == NULL) {
            printf("%s(): SecretSkin_chacha_20_poly1305_init_key failed!\n", __func__);
            break;
        }

        EVP_CIPHER_CTX_set_num(ctx, 0);

        ok = 1;
    }while (0);

    return ok;
}

int SecretSkin_chacha_20_cleanup(EVP_CIPHER_CTX *ctx)
{
    TCipherInfo*    ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if (ptCipherInfo != NULL) {
        VMF_DCE_Release(ptCipherInfo->ptHandle);
        free(ptCipherInfo);
        EVP_CIPHER_CTX_set_cipher_data(ctx, NULL);
    }
    return 1;
}

int SecretSkin_chacha_20_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_STATE_T tDCEState;
    TCipherInfo*        ptCipherInfo = NULL;
#ifdef TIME_PROFILE
    static unsigned int dwWorkingTime = 0;
#endif

    ptCipherInfo = (TCipherInfo*)(EVP_CIPHER_CTX_get_cipher_data(ctx));
    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &inl;

#ifdef TIME_PROFILE
    gettimeofday(&ptCipherInfo->tGetStartTime, NULL);
#endif

    if(0 != VMF_DCE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return -1;
    }

#ifdef TIME_PROFILE
    gettimeofday(&ptCipherInfo->tGetStopTime, NULL);
    dwWorkingTime += ptCipherInfo->tGetStopTime.tv_sec * 1000000 + ptCipherInfo->tGetStopTime.tv_usec - ptCipherInfo->tGetStartTime.tv_sec * 1000000 - ptCipherInfo->tGetStartTime.tv_usec;
    //printf("dwWorkingTime = %u\n", dwWorkingTime);

    if(out && (!in)) {
        float fTotalWorkingTimeMs = (float)dwWorkingTime / 1000;
        printf("Total ProcessOneFrame time : %f ms\n", fTotalWorkingTimeMs);
        return 0;
    }
#endif

    // Return dst data size when using EVP_CIPH_FLAG_CUSTOM_CIPHER flag.
    return (int)(*tDCEState.pdwDstDataSize);
}

int SecretSkin_chacha_20_poly1305_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_STATE_T     tDCEState;
    size_t              dwTagSize = 0;
    size_t              dwOutlen = inl;
    TCipherInfo*        ptCipherInfo = NULL;

    ptCipherInfo = (TCipherInfo*)(EVP_CIPHER_CTX_get_cipher_data(ctx));

    if(!out) {
        ptCipherInfo->Context.tCHACHA.pbyAadData = calloc(1, inl);
        memcpy(ptCipherInfo->Context.tCHACHA.pbyAadData, in, inl);
        ptCipherInfo->Context.tCHACHA.aad = inl;
        return inl;
    }

    if(out && (!in)) {
        /* EVP_*Final() doesn't return any data */
        return 0;
    }

    if (!EVP_CIPHER_CTX_encrypting(ctx) && !ptCipherInfo->Context.tCHACHA.tag_len)
        return -1;

    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &dwOutlen;
    tDCEState.pbyTagData = ptCipherInfo->Context.tCHACHA.tag;
    dwTagSize = sizeof(ptCipherInfo->Context.tCHACHA.tag);
    tDCEState.pdwTagDataSize = &dwTagSize;
    tDCEState.pbyAadData = ptCipherInfo->Context.tCHACHA.pbyAadData;
    tDCEState.dwAadDataSize = ptCipherInfo->Context.tCHACHA.aad;

    if(0 != VMF_DCE_AE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return -1;
    }

    ptCipherInfo->Context.tCHACHA.tag_len = dwTagSize;

    // Return dst data size when using EVP_CIPH_FLAG_CUSTOM_CIPHER flag.
    return (int)(*tDCEState.pdwDstDataSize);
}

int SecretSkin_chacha_20_poly1305_ctrl(EVP_CIPHER_CTX *ctx, int type, int arg, void *ptr)
{
    TCipherInfo* ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if(ptCipherInfo == NULL) {
        ptCipherInfo = (TCipherInfo *)calloc(sizeof(TCipherInfo), 1);
        EVP_CIPHER_CTX_set_cipher_data(ctx, ptCipherInfo);
    }

    switch(type) {
    case EVP_CTRL_INIT:
        /*
        if (actx == NULL)
            EVP_CIPHER_CTX_set_cipher_data(ctx, OPENSSL_zalloc(sizeof(*actx)));
            actx = (EVP_CHACHA_AEAD_CTX *)EVP_CIPHER_CTX_get_cipher_data(ctx);
            //actx = ctx->cipher_data = OPENSSL_zalloc(sizeof(*actx) + Poly1305_ctx_size());
        if (actx == NULL) {
            EVPerr(EVP_F_CHACHA20_POLY1305_CTRL, EVP_R_INITIALIZATION_ERROR);
            return 0;
        }
        */
        ptCipherInfo->Context.tCHACHA.len.aad = 0;
        ptCipherInfo->Context.tCHACHA.len.text = 0;
        ptCipherInfo->Context.tCHACHA.aad = 0;
        ptCipherInfo->Context.tCHACHA.mac_inited = 0;
        ptCipherInfo->Context.tCHACHA.tag_len = 0;
        ptCipherInfo->Context.tCHACHA.nonce_len = 12;
        ptCipherInfo->Context.tCHACHA.tls_payload_length = NO_TLS_PAYLOAD_LENGTH;
        memset(ptCipherInfo->Context.tCHACHA.tls_aad, 0, POLY1305_BLOCK_SIZE);
        return 1;
    /*
        case EVP_CTRL_COPY:
            if (actx) {
                EVP_CIPHER_CTX *dst = (EVP_CIPHER_CTX *)ptr;

                EVP_CIPHER_CTX_set_cipher_data(ctx, OPENSSL_memdup(actx, sizeof(*actx)));
                if (EVP_CIPHER_CTX_get_cipher_data(dst) == NULL) {
                    EVPerr(EVP_F_CHACHA20_POLY1305_CTRL, EVP_R_COPY_ERROR);
                    return 0;
                }
            }
            return 1;
    */
    case EVP_CTRL_GET_IVLEN:
        *(int *)ptr = ptCipherInfo->Context.tCHACHA.nonce_len;
        return 1;

    case EVP_CTRL_AEAD_SET_IVLEN:
        if (arg <= 0 || arg > CHACHA20_POLY1305_MAX_IVLEN)
            return 0;
        ptCipherInfo->Context.tCHACHA.nonce_len = arg;
        return 1;

    case EVP_CTRL_AEAD_SET_IV_FIXED:
        if (arg != 12)
            return 0;
        ptCipherInfo->Context.tCHACHA.nonce[0] = ptCipherInfo->Context.tCHACHA.key.counter[1] = CHACHA_U8TOU32((unsigned char *)ptr);
        ptCipherInfo->Context.tCHACHA.nonce[1] = ptCipherInfo->Context.tCHACHA.key.counter[2] = CHACHA_U8TOU32((unsigned char *)ptr+4);
        ptCipherInfo->Context.tCHACHA.nonce[2] = ptCipherInfo->Context.tCHACHA.key.counter[3] = CHACHA_U8TOU32((unsigned char *)ptr+8);
        return 1;

    case EVP_CTRL_AEAD_SET_TAG:
        if (arg <= 0 || arg > POLY1305_BLOCK_SIZE)
            return 0;
        if (ptr != NULL) {
            memcpy(ptCipherInfo->Context.tCHACHA.tag, ptr, arg);
            ptCipherInfo->Context.tCHACHA.tag_len = arg;
        }
        return 1;

    case EVP_CTRL_AEAD_GET_TAG:
        if (arg <= 0 || arg > POLY1305_BLOCK_SIZE || !EVP_CIPHER_CTX_encrypting(ctx))
            return 0;
        memcpy(ptr, ptCipherInfo->Context.tCHACHA.tag, arg);
        return 1;
    case EVP_CTRL_AEAD_TLS1_AAD:
        if (arg != EVP_AEAD_TLS1_AAD_LEN)
            return 0;
        {
            unsigned int len;
            unsigned char *aad = ptr;

            memcpy(ptCipherInfo->Context.tCHACHA.tls_aad, ptr, EVP_AEAD_TLS1_AAD_LEN);
            len = aad[EVP_AEAD_TLS1_AAD_LEN - 2] << 8 | aad[EVP_AEAD_TLS1_AAD_LEN - 1];
            aad = ptCipherInfo->Context.tCHACHA.tls_aad;
            if (!EVP_CIPHER_CTX_encrypting(ctx)) {
                if (len < POLY1305_BLOCK_SIZE)
                    return 0;
                len -= POLY1305_BLOCK_SIZE;     /* discount attached tag */
                aad[EVP_AEAD_TLS1_AAD_LEN - 2] = (unsigned char)(len >> 8);
                aad[EVP_AEAD_TLS1_AAD_LEN - 1] = (unsigned char)len;
            }
            ptCipherInfo->Context.tCHACHA.tls_payload_length = len;

            /*
             * merge record sequence number as per RFC7905
             */
            ptCipherInfo->Context.tCHACHA.key.counter[1] = ptCipherInfo->Context.tCHACHA.nonce[0];
            ptCipherInfo->Context.tCHACHA.key.counter[2] = ptCipherInfo->Context.tCHACHA.nonce[1] ^ CHACHA_U8TOU32(aad);
            ptCipherInfo->Context.tCHACHA.key.counter[3] = ptCipherInfo->Context.tCHACHA.nonce[2] ^ CHACHA_U8TOU32(aad+4);
            ptCipherInfo->Context.tCHACHA.mac_inited = 0;

            return POLY1305_BLOCK_SIZE;         /* tag length */
        }

    case EVP_CTRL_AEAD_SET_MAC_KEY:
        /* no-op */
        return 1;

    default:
        return -1;
    }
}

void SecretSkin_load_chacha_cipher()
{
    Loading_SecretSkin_chacha_20();
    Loading_SecretSkin_chacha_20_poly1305();
}

void SecretSkin_free_chacha_cipher()
{
    EVP_CIPHER_meth_free(SecretSkin_chacha_20);
    EVP_CIPHER_meth_free(SecretSkin_chacha_20_poly1305);
}

void Loading_SecretSkin_chacha_20()
{
    if (SecretSkin_chacha_20 == NULL
        && ((SecretSkin_chacha_20 = EVP_CIPHER_meth_new(NID_chacha20, 1, CHACHA_KEY_SIZE)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_chacha_20, CHACHA_CTR_SIZE)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_chacha_20, EVP_CIPH_CUSTOM_IV | EVP_CIPH_ALWAYS_CALL_INIT | EVP_CIPH_FLAG_CUSTOM_CIPHER)
            || !EVP_CIPHER_meth_set_init(SecretSkin_chacha_20, SecretSkin_chacha_20_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_chacha_20, SecretSkin_chacha_20_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_chacha_20, SecretSkin_chacha_20_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_chacha_20,  0)
            /*|| !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_chacha_20, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_chacha_20, EVP_CIPHER_get_asn1_iv)
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_chacha_20, SecretSkin_aria_gcm_ctrl)*/)) {
        printf("Loading_SecretSkin_chacha_20 failed\n");
        EVP_CIPHER_meth_free(SecretSkin_chacha_20);
        SecretSkin_chacha_20 = NULL;
    }
    //else {
    //  printf("Loading_SecretSkin_chacha_20 success\n");
    //}
}

void Loading_SecretSkin_chacha_20_poly1305()
{
    if (SecretSkin_chacha_20_poly1305 == NULL
        && ((SecretSkin_chacha_20_poly1305 = EVP_CIPHER_meth_new(NID_chacha20_poly1305, 1, CHACHA_KEY_SIZE)) == NULL
            || !EVP_CIPHER_meth_set_iv_length(SecretSkin_chacha_20_poly1305, CHACHA20_POLY1305_MAX_IVLEN)
            || !EVP_CIPHER_meth_set_flags(SecretSkin_chacha_20_poly1305, EVP_CIPH_FLAG_AEAD_CIPHER | EVP_CIPH_CUSTOM_IV |
                                          EVP_CIPH_ALWAYS_CALL_INIT | EVP_CIPH_CTRL_INIT |
                                          EVP_CIPH_CUSTOM_COPY | EVP_CIPH_FLAG_CUSTOM_CIPHER |
                                          EVP_CIPH_CUSTOM_IV_LENGTH)
            || !EVP_CIPHER_meth_set_init(SecretSkin_chacha_20_poly1305, SecretSkin_chacha_20_poly1305_init_key)
            || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_chacha_20_poly1305, SecretSkin_chacha_20_poly1305_cipher)
            || !EVP_CIPHER_meth_set_cleanup(SecretSkin_chacha_20_poly1305, SecretSkin_chacha_20_cleanup)
            || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_chacha_20_poly1305,  0)
            /*|| !EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_chacha_20_poly1305, EVP_CIPHER_set_asn1_iv)
            || !EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_chacha_20_poly1305, EVP_CIPHER_get_asn1_iv)*/
            || !EVP_CIPHER_meth_set_ctrl(SecretSkin_chacha_20_poly1305, SecretSkin_chacha_20_poly1305_ctrl))) {
        printf("Loading_SecretSkin_chacha_20_poly1305 failed\n");
        EVP_CIPHER_meth_free(SecretSkin_chacha_20_poly1305);
        SecretSkin_chacha_20_poly1305 = NULL;
    }
    //else {
    //  printf("Loading_SecretSkin_chacha_20_poly1305 success\n");
    //}
}

