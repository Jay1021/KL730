#include <string.h>
#include <stdio.h>
#include "SecretSkin_Sm4.h"

EVP_CIPHER *SecretSkin_sm4_ecb = NULL;
EVP_CIPHER *SecretSkin_sm4_cbc = NULL;
EVP_CIPHER *SecretSkin_sm4_ctr = NULL;

int SecretSkin_sm4_init_key(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv, int enc)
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
    InitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_SM4;
    InitOpt.pbyKey = sfzutf_discard_const(key);
    InitOpt.dwKeylen = EVP_CIPHER_CTX_key_length(ctx);
    InitOpt.pbyIV = sfzutf_discard_const(iv);
    InitOpt.dwBlockSize = EVP_CIPHER_CTX_block_size(ctx);
    InitOpt.dwIVlen = EVP_CIPHER_CTX_iv_length(ctx);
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
    }

    ptCipherInfo->ptHandle = VMF_DCE_Init(&InitOpt);
    if (ptCipherInfo->ptHandle == NULL) {
        printf("[%s:%s:%u] SecretSkin_des_init_key fail\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    EVP_CIPHER_CTX_set_num(ctx, 0);
    return 1;
}

int SecretSkin_sm4_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_STATE_T     tDCEState;
    size_t              dwOutlen = inl;
    TCipherInfo*        ptCipherInfo = NULL;

    ptCipherInfo    = (TCipherInfo *)(EVP_CIPHER_CTX_get_cipher_data(ctx));
    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &dwOutlen;

    if (0 != VMF_DCE_ProcessOneFrame(ptCipherInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    // Return dst data size when using EVP_CIPH_FLAG_CUSTOM_CIPHER flag.
    return (int)(*tDCEState.pdwDstDataSize);
}

int SecretSkin_sm4_cleanup(EVP_CIPHER_CTX *ctx)
{
    TCipherInfo*    ptCipherInfo = (TCipherInfo *)EVP_CIPHER_CTX_get_cipher_data(ctx);

    if (ptCipherInfo != NULL) {
        VMF_DCE_Release(ptCipherInfo->ptHandle);
        free(ptCipherInfo);
        EVP_CIPHER_CTX_set_cipher_data(ctx, NULL);
    }

    return 1;
}

void SecretSkin_load_sm4_cipher()
{
    Loading_SecretSkin_sm4_ecb();
    Loading_SecretSkin_sm4_cbc();
    Loading_SecretSkin_sm4_ctr();
}

void SecretSkin_free_sm4_cipher()
{
    EVP_CIPHER_meth_free(SecretSkin_sm4_ecb);
    EVP_CIPHER_meth_free(SecretSkin_sm4_cbc);
    EVP_CIPHER_meth_free(SecretSkin_sm4_ctr);
}

void Loading_SecretSkin_sm4_ecb()
{
    if( (SecretSkin_sm4_ecb == NULL)
       && (((SecretSkin_sm4_ecb = EVP_CIPHER_meth_new(NID_sm4_ecb, 16, 16)) == NULL)
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_sm4_ecb, 0)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_sm4_ecb, 0 | EVP_CIPH_ECB_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER)
           || !EVP_CIPHER_meth_set_init(SecretSkin_sm4_ecb, SecretSkin_sm4_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_sm4_ecb, SecretSkin_sm4_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_sm4_ecb, SecretSkin_sm4_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_sm4_ecb, 0))) {
        printf("Loading_SecretSkin_sm4_ecb failed\n");
        EVP_CIPHER_meth_free(SecretSkin_sm4_ecb);
        SecretSkin_sm4_ecb = NULL;
    }
}

void Loading_SecretSkin_sm4_cbc()
{
    if( (SecretSkin_sm4_cbc == NULL)
       && (((SecretSkin_sm4_cbc = EVP_CIPHER_meth_new(NID_sm4_cbc, 16, 16)) == NULL)
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_sm4_cbc, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_sm4_cbc, 0 | EVP_CIPH_CBC_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER)
           || !EVP_CIPHER_meth_set_init(SecretSkin_sm4_cbc, SecretSkin_sm4_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_sm4_cbc, SecretSkin_sm4_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_sm4_cbc, SecretSkin_sm4_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_sm4_cbc, 0))) {
        printf("Loading_SecretSkin_sm4_cbc failed\n");
        EVP_CIPHER_meth_free(SecretSkin_sm4_cbc);
        SecretSkin_sm4_cbc = NULL;
    }
}

void Loading_SecretSkin_sm4_ctr()
{
    if( (SecretSkin_sm4_ctr == NULL)
       && (((SecretSkin_sm4_ctr = EVP_CIPHER_meth_new(NID_sm4_ctr, 1, 16)) == NULL)
           || !EVP_CIPHER_meth_set_iv_length(SecretSkin_sm4_ctr, 16)
           || !EVP_CIPHER_meth_set_flags(SecretSkin_sm4_ctr, 0 | EVP_CIPH_CTR_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER)
           || !EVP_CIPHER_meth_set_init(SecretSkin_sm4_ctr, SecretSkin_sm4_init_key)
           || !EVP_CIPHER_meth_set_do_cipher(SecretSkin_sm4_ctr, SecretSkin_sm4_cipher)
           || !EVP_CIPHER_meth_set_cleanup(SecretSkin_sm4_ctr, SecretSkin_sm4_cleanup)
           || !EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_sm4_ctr, 0))) {
        printf("Loading_SecretSkin_sm4_ctr failed\n");
        EVP_CIPHER_meth_free(SecretSkin_sm4_ctr);
        SecretSkin_sm4_ctr = NULL;
    }
}
