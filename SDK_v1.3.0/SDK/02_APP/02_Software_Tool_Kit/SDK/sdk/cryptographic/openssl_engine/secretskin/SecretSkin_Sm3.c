#include <string.h>
#include <stdio.h>

#include "SecretSkin_Sm3.h"

EVP_MD   *SecretSkin_sm3_md = NULL;

static int SecretSkin_sm3_update(EVP_MD_CTX *ctx, const void *data, size_t count);
static int SecretSkin_sm3_init(EVP_MD_CTX *ctx)
{
    THashInfo*  ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);
    VMF_DCE_INITOPT_T   InitOpt;

    if (ptHashInfo == NULL) {
        printf("[%s:%s:%d] hash info is NULL !\n",
               __func__, __FILE__, __LINE__);
        return 0;
    }
    memset(ptHashInfo, 0, sizeof(THashInfo));
    memset(&InitOpt, 0, sizeof(InitOpt));
    InitOpt.eOpMode = VMF_DCE_OP_HASH;
    InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SM3;
    InitOpt.dwBlockSize = SS_SM3_BLOCK_SIZE;

    ptHashInfo->ptHandle = VMF_DCE_Init(&InitOpt);
    ptHashInfo->eAlgorithm = InitOpt.eAlgorithm;
    if (ptHashInfo->ptHandle == NULL) {
        printf("[%s:%s:%u] VMF_DCE_Init fail\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    EVP_MD_CTX_set_update_fn(ctx, SecretSkin_sm3_update);
    return 1;
}

static int SecretSkin_sm3_update(EVP_MD_CTX *ctx, const void *data, size_t count)
{
    THashInfo           *ptHashInfo;
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=count, dwNewBuffSz, dwBlockSize=0;
    const unsigned char *pbyIn=data;

    ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);
    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    switch (ptHashInfo->eAlgorithm) {
    case VMF_SYM_ALGO_HASH_SM3:
        dwBlockSize = SS_SM3_BLOCK_SIZE;
        break;
    default:
        printf("[%s:%s:%u] Hash type not support\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    if (count <= 0) {
        return (count == 0);
    } else if ((dwInputSz+ptHashInfo->dwBuffUsedLen) < dwBlockSize) {
        memcpy(ptHashInfo->abyBuff + ptHashInfo->dwBuffUsedLen, pbyIn, dwInputSz);
        ptHashInfo->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+ptHashInfo->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && ptHashInfo->dwBuffUsedLen != 0) {

        unsigned int dwPaddingSize = dwBlockSize - ptHashInfo->dwBuffUsedLen;

        memcpy(ptHashInfo->abyBuff + ptHashInfo->dwBuffUsedLen, pbyIn, dwPaddingSize);
        ptHashInfo->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = ptHashInfo->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;

        if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            return 0;
        }
        ptHashInfo->dwHasHashedLen += dwBlockSize;
    }

    while (dwLeftSz > 0) {
        if (dwLeftSz > VMF_MAX_PROCESS_DATA_SIZE) {
            dwInputSz = VMF_MAX_PROCESS_DATA_SIZE;
            dwLeftSz -= VMF_MAX_PROCESS_DATA_SIZE;
        } else {
            dwInputSz = dwLeftSz;
            dwLeftSz = 0;
        }

        tDCEState.pbySrcData = sfzutf_discard_const(pbyIn);
        tDCEState.dwSrcDataSize = dwInputSz;
        pbyIn += dwInputSz;

        if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            return 0;
        }

        ptHashInfo->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(ptHashInfo->abyBuff, pbyIn, dwNewBuffSz);
        ptHashInfo->dwBuffUsedLen = dwNewBuffSz;
    }

    return 1;
}

static int SecretSkin_sm3_final(EVP_MD_CTX *ctx, unsigned char *md)
{
    THashInfo           *ptHashInfo;
    VMF_DCE_STATE_T     tDCEState;
    size_t              dwMdSize = SS_SM3_DIGEST_LENGTH, dwTagSize = 0;
    

    ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);
    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    switch (ptHashInfo->eAlgorithm) {
    case VMF_SYM_ALGO_HASH_SM3:
        dwMdSize = SS_SM3_DIGEST_LENGTH;
        break;
    default:
        printf("[%s:%s:%u] Hash type not support\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    tDCEState.pbyTagData = md;
    tDCEState.pdwTagDataSize = &dwTagSize;

    if (ptHashInfo->dwBuffUsedLen != 0) {
        tDCEState.pbySrcData = ptHashInfo->abyBuff;
        tDCEState.dwSrcDataSize = ptHashInfo->dwBuffUsedLen;
    } else {
        tDCEState.pbySrcData = NULL;
        tDCEState.dwSrcDataSize = 0;
    }

    if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
        printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    if (*tDCEState.pdwTagDataSize != dwMdSize) {
        printf("[%s:%s:%d] Md message size is not equal %zu\n", __func__, __FILE__, __LINE__, dwMdSize);
        return 0;
    }
    ptHashInfo->dwHasHashedLen += ptHashInfo->dwBuffUsedLen;

    return 1;
}

static int SecretSkin_sm3_cleanup(EVP_MD_CTX *ctx)
{
    THashInfo*  ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);

    if (ptHashInfo != NULL) {
        VMF_DCE_Release(ptHashInfo->ptHandle);
    }
    return 1;
}

void Loading_SecretSkin_sm3_md()
{
    SecretSkin_sm3_md = EVP_MD_meth_new(NID_sm3, NID_sm3WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sm3_md, SS_SM3_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sm3_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sm3_md, SecretSkin_sm3_init);
    EVP_MD_meth_set_update(SecretSkin_sm3_md, SecretSkin_sm3_update);
    EVP_MD_meth_set_final(SecretSkin_sm3_md, SecretSkin_sm3_final);
    EVP_MD_meth_set_flags(SecretSkin_sm3_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sm3_md, SecretSkin_sm3_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sm3_md, SecretSkin_sm3_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sm3_md, SS_SM3_BLOCK_SIZE);
    EVP_MD_meth_set_app_datasize(SecretSkin_sm3_md, sizeof(THashInfo));
}

void SecretSkin_load_sm3_md()
{
    Loading_SecretSkin_sm3_md();
}

void SecretSkin_free_sm3_md()
{
    EVP_MD_meth_free(SecretSkin_sm3_md);
}


