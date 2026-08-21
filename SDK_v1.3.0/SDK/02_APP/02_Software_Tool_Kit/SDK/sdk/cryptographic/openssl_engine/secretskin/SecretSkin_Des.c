#include "SecretSkin_Des.h"

#include <string.h>
#include <stdio.h>

EVP_CIPHER   *SecretSkin_des_ecb = NULL;
EVP_CIPHER   *SecretSkin_des_cbc = NULL;
EVP_CIPHER   *SecretSkin_des_ede3_ecb = NULL;
EVP_CIPHER   *SecretSkin_des_ede3_cbc = NULL;

int SecretSkin_des_init_key(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv, int enc)
{
    unsigned long       ulCipherMode;
    VMF_DCE_HANDLE_T* ptHandle = NULL;
    VMF_DCE_INITOPT_T InitOpt;

    ulCipherMode = EVP_CIPHER_CTX_mode(ctx);

    memset(&InitOpt, 0, sizeof(InitOpt));
    InitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_DES;
    InitOpt.pbyKey = sfzutf_discard_const(key);
    InitOpt.dwKeylen = EVP_CIPHER_CTX_key_length(ctx);
    InitOpt.pbyIV = sfzutf_discard_const(iv);
    InitOpt.dwIVlen = EVP_CIPHER_CTX_iv_length(ctx);
    InitOpt.dwBlockSize = EVP_CIPHER_CTX_block_size(ctx);

    if (InitOpt.dwKeylen > 8) {
        InitOpt.eAlgorithm = VMF_SYM_ALGO_CIPHER_TRIPLE_DES;
    }

    if (enc) {
        InitOpt.eOpMode = VMF_DCE_OP_ENCRYPT;
    } else {
        InitOpt.eOpMode = VMF_DCE_OP_DECRYPT;
    }

    if (ulCipherMode == EVP_CIPH_ECB_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_ECB;
    } else if (ulCipherMode == EVP_CIPH_CBC_MODE) {
        InitOpt.eMode = VMF_SYM_MODE_CIPHER_CBC;
    } else {
        printf("[%s:%s:%u] Unsupport mode\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    ptHandle = VMF_DCE_Init(&InitOpt);
    if (ptHandle == NULL) {
        printf("[%s:%s:%u] SecretSkin_des_init_key fail\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    if(EVP_CIPHER_CTX_get_cipher_data(ctx) == NULL)
        EVP_CIPHER_CTX_set_cipher_data(ctx, ptHandle);

    EVP_CIPHER_CTX_set_num(ctx, 0);
    return 1;
}

int SecretSkin_des_cleanup(EVP_CIPHER_CTX *ctx)
{
    VMF_DCE_Release(EVP_CIPHER_CTX_set_cipher_data(ctx, NULL));

    return 1;
}

int SecretSkin_des_cipher(EVP_CIPHER_CTX *ctx, unsigned char *out, const unsigned char *in, size_t inl)
{
    VMF_DCE_HANDLE_T* ptHandle = NULL;
    VMF_DCE_STATE_T tDCEState;
    size_t dwOutlen = inl;

    ptHandle    = (VMF_DCE_HANDLE_T *)(EVP_CIPHER_CTX_get_cipher_data(ctx));
    memset(&tDCEState, 0, sizeof(tDCEState));
    tDCEState.pbySrcData = sfzutf_discard_const(in);
    tDCEState.pbyDstData = out;
    tDCEState.dwSrcDataSize = inl;
    tDCEState.pdwDstDataSize = &dwOutlen;

    if (0 != VMF_DCE_ProcessOneFrame(ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    // Return dst data size when using EVP_CIPH_FLAG_CUSTOM_CIPHER flag.
    return (int)(*tDCEState.pdwDstDataSize);
}

void SecretSkin_load_des_cipher()
{
    Loading_SecretSkin_des_ecb();
    Loading_SecretSkin_des_cbc();
    Loading_SecretSkin_des_ede3_ecb();
    Loading_SecretSkin_des_ede3_cbc();
}

void SecretSkin_free_des_cipher()
{
    EVP_CIPHER_meth_free(SecretSkin_des_ecb);
    EVP_CIPHER_meth_free(SecretSkin_des_cbc);
    EVP_CIPHER_meth_free(SecretSkin_des_ede3_ecb);
    EVP_CIPHER_meth_free(SecretSkin_des_ede3_cbc);
    SecretSkin_des_ecb = NULL;
    SecretSkin_des_cbc = NULL;
    SecretSkin_des_ede3_ecb = NULL;
    SecretSkin_des_ede3_cbc = NULL;
}

void Loading_SecretSkin_des_ecb()
{
    SecretSkin_des_ecb = EVP_CIPHER_meth_new(NID_des_ecb, 8, 8);
    EVP_CIPHER_meth_set_iv_length(SecretSkin_des_ecb, 0);
    EVP_CIPHER_meth_set_flags(SecretSkin_des_ecb, 0 | EVP_CIPH_ECB_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER);
    EVP_CIPHER_meth_set_init(SecretSkin_des_ecb, SecretSkin_des_init_key);
    EVP_CIPHER_meth_set_do_cipher(SecretSkin_des_ecb, SecretSkin_des_cipher);
    EVP_CIPHER_meth_set_cleanup(SecretSkin_des_ecb, SecretSkin_des_cleanup);
    EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_des_ecb, 0);
    EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_des_ecb, EVP_CIPHER_set_asn1_iv);
    EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_des_ecb, EVP_CIPHER_get_asn1_iv);
}

void Loading_SecretSkin_des_cbc()
{
    SecretSkin_des_cbc = EVP_CIPHER_meth_new(NID_des_cbc, 8, 8);
    EVP_CIPHER_meth_set_iv_length(SecretSkin_des_cbc, 8);
    EVP_CIPHER_meth_set_flags(SecretSkin_des_cbc, 0 | EVP_CIPH_CBC_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER);
    EVP_CIPHER_meth_set_init(SecretSkin_des_cbc, SecretSkin_des_init_key);
    EVP_CIPHER_meth_set_do_cipher(SecretSkin_des_cbc, SecretSkin_des_cipher);
    EVP_CIPHER_meth_set_cleanup(SecretSkin_des_cbc, SecretSkin_des_cleanup);
    EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_des_cbc, 0);
    EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_des_cbc, EVP_CIPHER_set_asn1_iv);
    EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_des_cbc, EVP_CIPHER_get_asn1_iv);
}

void Loading_SecretSkin_des_ede3_ecb()
{
    SecretSkin_des_ede3_ecb = EVP_CIPHER_meth_new(NID_des_ede3_ecb, 8, 24);
    EVP_CIPHER_meth_set_iv_length(SecretSkin_des_ede3_ecb, 0);
    EVP_CIPHER_meth_set_flags(SecretSkin_des_ede3_ecb, 0 | EVP_CIPH_ECB_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER);
    EVP_CIPHER_meth_set_init(SecretSkin_des_ede3_ecb, SecretSkin_des_init_key);
    EVP_CIPHER_meth_set_do_cipher(SecretSkin_des_ede3_ecb, SecretSkin_des_cipher);
    EVP_CIPHER_meth_set_cleanup(SecretSkin_des_ede3_ecb, SecretSkin_des_cleanup);
    EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_des_ede3_ecb, 0);
    EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_des_ede3_ecb, EVP_CIPHER_set_asn1_iv);
    EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_des_ede3_ecb, EVP_CIPHER_get_asn1_iv);
}

void Loading_SecretSkin_des_ede3_cbc()
{
    SecretSkin_des_ede3_cbc = EVP_CIPHER_meth_new(NID_des_ede3_cbc, 8, 24);
    EVP_CIPHER_meth_set_iv_length(SecretSkin_des_ede3_cbc, 8);
    EVP_CIPHER_meth_set_flags(SecretSkin_des_ede3_cbc, 0 | EVP_CIPH_CBC_MODE | EVP_CIPH_FLAG_CUSTOM_CIPHER);
    EVP_CIPHER_meth_set_init(SecretSkin_des_ede3_cbc, SecretSkin_des_init_key);
    EVP_CIPHER_meth_set_do_cipher(SecretSkin_des_ede3_cbc, SecretSkin_des_cipher);
    EVP_CIPHER_meth_set_cleanup(SecretSkin_des_ede3_cbc, SecretSkin_des_cleanup);
    EVP_CIPHER_meth_set_impl_ctx_size(SecretSkin_des_ede3_cbc, 0);
    EVP_CIPHER_meth_set_set_asn1_params(SecretSkin_des_ede3_cbc, EVP_CIPHER_set_asn1_iv);
    EVP_CIPHER_meth_set_get_asn1_params(SecretSkin_des_ede3_cbc, EVP_CIPHER_get_asn1_iv);
}

