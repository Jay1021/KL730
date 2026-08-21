#include <string.h>
#include <stdio.h>

#include "SecretSkin_Sha.h"
#include <openssl/sha.h>

EVP_MD   *SecretSkin_sha_md = NULL;
EVP_MD   *SecretSkin_sha224_md = NULL;
EVP_MD   *SecretSkin_sha256_md = NULL;
EVP_MD   *SecretSkin_sha384_md = NULL;
EVP_MD   *SecretSkin_sha512_md = NULL;

static int SecretSkin_sha_update(EVP_MD_CTX *ctx, const void *data, size_t count);

static inline int sha_init(EVP_MD_CTX *ctx, VMF_DCE_ENCRYPT_ALGO eAlgorithm, unsigned int dwBlockSize)
{
    THashInfo*  ptHashInfo = NULL;
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        if ( unlikely( (NULL == ctx) || 
                        (NULL == (ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx))) ) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): hash info is NULL!\n", 
                    __func__, eAlgorithm, dwBlockSize);
            break;
        }
        memset(ptHashInfo, 0, sizeof(THashInfo));

        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = eAlgorithm;
        InitOpt.dwBlockSize = dwBlockSize;

        ptHashInfo->ptHandle = VMF_DCE_Init(&InitOpt);
        ptHashInfo->eAlgorithm = InitOpt.eAlgorithm;
        if ( unlikely (NULL == ptHashInfo->ptHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, eAlgorithm, dwBlockSize);
            break;
        }

        EVP_MD_CTX_set_update_fn(ctx, SecretSkin_sha_update);
        ok = 1;
    } while (0);

    return ok;
}

static int SecretSkin_sha1_init(EVP_MD_CTX *ctx)
{
    return sha_init(ctx, VMF_SYM_ALGO_HASH_SHA1, SHA_CBLOCK);
}

static int SecretSkin_sha224_init(EVP_MD_CTX *ctx)
{
    return sha_init(ctx, VMF_SYM_ALGO_HASH_SHA224, SHA_CBLOCK);
}

static int SecretSkin_sha256_init(EVP_MD_CTX *ctx)
{
    return sha_init(ctx, VMF_SYM_ALGO_HASH_SHA256, SHA_CBLOCK);
}

static int SecretSkin_sha384_init(EVP_MD_CTX *ctx)
{
    return sha_init(ctx, VMF_SYM_ALGO_HASH_SHA384, SHA512_CBLOCK);
}

static int SecretSkin_sha512_init(EVP_MD_CTX *ctx)
{
    return sha_init(ctx, VMF_SYM_ALGO_HASH_SHA512, SHA512_CBLOCK);
}

static int SecretSkin_sha_update(EVP_MD_CTX *ctx, const void *data, size_t count)
{
    THashInfo           *ptHashInfo;
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=count, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);
    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    switch (ptHashInfo->eAlgorithm) {
        case VMF_SYM_ALGO_HASH_SHA1:
            dwDstDataSize = 20;
            dwBlockSize = SHA_CBLOCK;
            break;
        case VMF_SYM_ALGO_HASH_SHA224:
            dwDstDataSize = 28;
            dwBlockSize = SHA_CBLOCK;
            break;
        case VMF_SYM_ALGO_HASH_SHA256:
            dwDstDataSize = 32;
            dwBlockSize = SHA_CBLOCK;
            break;
        case VMF_SYM_ALGO_HASH_SHA384:
            dwDstDataSize = 48;
            dwBlockSize = SHA512_CBLOCK;
            break;
        case VMF_SYM_ALGO_HASH_SHA512:
            dwDstDataSize= 64;
            dwBlockSize = SHA512_CBLOCK;
            break;
        default:
            printf("[%s:%s:%u] Hash type not support\n", __func__, __FILE__, __LINE__);
            return 0;
    }

#if 0
    printf("[SecretSkin_SHA1] update input size is %d, buffer size is %d, ctx is %p\n", count, ptHashInfo->dwBuffUsedLen, ctx);
#endif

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
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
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
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;
        pbyIn += dwInputSz;

        if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        ptHashInfo->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(ptHashInfo->abyBuff, pbyIn, dwNewBuffSz);
        ptHashInfo->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

static int SecretSkin_sha_final(EVP_MD_CTX *ctx, unsigned char *md)
{
    THashInfo       *ptHashInfo = NULL;
    VMF_DCE_STATE_T tDCEState;
    size_t          dwMdSize = 0;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        if ( unlikely( (NULL == ctx) ||
                        (NULL == (ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx))) ) ) {
            printf("%s(): hash info is NULL!\n", __func__);
            break;
        }

        switch (ptHashInfo->eAlgorithm) {
        case VMF_SYM_ALGO_HASH_SHA1:
            dwMdSize = SHA_DIGEST_LENGTH;
            dwDstDataSize = 20;
            break;
        case VMF_SYM_ALGO_HASH_SHA224:
            dwMdSize = SHA224_DIGEST_LENGTH;
            dwDstDataSize = 28;
            break;
        case VMF_SYM_ALGO_HASH_SHA256:
            dwMdSize = SHA256_DIGEST_LENGTH;
            dwDstDataSize = 32;
            break;
        case VMF_SYM_ALGO_HASH_SHA384:
            dwMdSize = SHA384_DIGEST_LENGTH;
            dwDstDataSize = 48;
            break;
        case VMF_SYM_ALGO_HASH_SHA512:
            dwMdSize = SHA512_DIGEST_LENGTH;
            dwDstDataSize = 64;
            break;
        default:
            printf("%s(eAlgorithm=%d): Hash type is not supported!\n", 
                    __func__, ptHashInfo->eAlgorithm);
            break;
        }

        if (0 == dwMdSize)
            break;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (ptHashInfo->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = ptHashInfo->abyBuff;
            tDCEState.dwSrcDataSize = ptHashInfo->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(ptHashInfo->ptHandle, &tDCEState)) {
            printf("%s(eAlgorithm=%d): VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__, ptHashInfo->eAlgorithm);
            break;
        }

        if (*tDCEState.pdwDstDataSize != dwMdSize) {
            printf("%s(eAlgorithm=%d): Md message size is not equal %zu\n", 
                    __func__, ptHashInfo->eAlgorithm, dwMdSize);
            break;
        }

        ptHashInfo->dwHasHashedLen += ptHashInfo->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

static int SecretSkin_sha_cleanup(EVP_MD_CTX *ctx)
{
    THashInfo*  ptHashInfo = (THashInfo *)EVP_MD_CTX_md_data(ctx);

    if (ptHashInfo != NULL) {
        VMF_DCE_Release(ptHashInfo->ptHandle);
    }
    return 1;
}

#if 0
static int SecretSkin_sha1_copy(EVP_MD_CTX *ctx_to, const EVP_MD_CTX *ctx_from)
{
    void            *ptCtxToMdData = EVP_MD_CTX_md_data(ctx_to);
    void            *ptCtxFromMdData = EVP_MD_CTX_md_data(ctx_from);
#ifdef _DJ_DEBUG_
    printf("[SecretSkin_SHA1] copy, from ctx %p to ctx %p\n", ctx_from, ctx_to);
#endif
    if (ctx_to == NULL) {
        printf("[%s:%s:%d] ctx_to NULL!\n", __func__, __FILE__, __LINE__);
        return 0;
    }
    if (ptCtxFromMdData == NULL && ptCtxToMdData == NULL)
        return 1;

    //No use StructPool anymore in sha1,256,512 since there's no API can set ctx->md_data in openSSL 1.1.1
    //ptCtxToMdData = StructPool_GetOne(g_phHashInfoPool);
    if (ptCtxToMdData == NULL) {
        printf("[%s:%s:%d] HashInfoList_GetOne Fail!\n", __func__, __FILE__, __LINE__);
        return 0;
    }
    if (ptCtxFromMdData == NULL) {
        printf("[%s:%s:%d] ctx_from->md_data NULL!\n", __func__, __FILE__, __LINE__);
        return 1;
    }
    memcpy(ptCtxToMdData, ptCtxFromMdData, sizeof(THashInfo));

    return 1;
}
#endif

void Loading_SecretSkin_sha_md()
{
    SecretSkin_sha_md = EVP_MD_meth_new(NID_sha1, NID_sha1WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sha_md, SHA_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sha_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sha_md, SecretSkin_sha1_init);
    EVP_MD_meth_set_update(SecretSkin_sha_md, SecretSkin_sha_update);
    EVP_MD_meth_set_final(SecretSkin_sha_md, SecretSkin_sha_final);
    EVP_MD_meth_set_flags(SecretSkin_sha_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sha_md, SecretSkin_sha1_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sha_md, SecretSkin_sha_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sha_md, SHA_CBLOCK);
    EVP_MD_meth_set_app_datasize(SecretSkin_sha_md, sizeof(THashInfo));
}

void Loading_SecretSkin_sha224_md()
{
    SecretSkin_sha224_md = EVP_MD_meth_new(NID_sha224, NID_sha224WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sha224_md, SHA224_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sha224_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sha224_md, SecretSkin_sha224_init);
    EVP_MD_meth_set_update(SecretSkin_sha224_md, SecretSkin_sha_update);
    EVP_MD_meth_set_final(SecretSkin_sha224_md, SecretSkin_sha_final);
    EVP_MD_meth_set_flags(SecretSkin_sha224_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sha224_md, SecretSkin_sha1_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sha224_md, SecretSkin_sha_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sha224_md, SHA_CBLOCK);
    EVP_MD_meth_set_app_datasize(SecretSkin_sha224_md, sizeof(THashInfo));
}

void Loading_SecretSkin_sha256_md()
{
    SecretSkin_sha256_md = EVP_MD_meth_new(NID_sha256, NID_sha256WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sha256_md, SHA256_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sha256_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sha256_md, SecretSkin_sha256_init);
    EVP_MD_meth_set_update(SecretSkin_sha256_md, SecretSkin_sha_update);
    EVP_MD_meth_set_final(SecretSkin_sha256_md, SecretSkin_sha_final);
    EVP_MD_meth_set_flags(SecretSkin_sha256_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sha256_md, SecretSkin_sha1_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sha256_md, SecretSkin_sha_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sha256_md, SHA256_CBLOCK);
    EVP_MD_meth_set_app_datasize(SecretSkin_sha256_md, sizeof(THashInfo));
}

void Loading_SecretSkin_sha384_md()
{
    SecretSkin_sha384_md = EVP_MD_meth_new(NID_sha384, NID_sha384WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sha384_md, SHA384_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sha384_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sha384_md, SecretSkin_sha384_init);
    EVP_MD_meth_set_update(SecretSkin_sha384_md, SecretSkin_sha_update);
    EVP_MD_meth_set_final(SecretSkin_sha384_md, SecretSkin_sha_final);
    EVP_MD_meth_set_flags(SecretSkin_sha384_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sha384_md, SecretSkin_sha1_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sha384_md, SecretSkin_sha_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sha384_md, SHA512_CBLOCK/*Same as sha512*/);
    EVP_MD_meth_set_app_datasize(SecretSkin_sha384_md, sizeof(THashInfo));
}

void Loading_SecretSkin_sha512_md()
{
    SecretSkin_sha512_md = EVP_MD_meth_new(NID_sha512, NID_sha512WithRSAEncryption);
    EVP_MD_meth_set_result_size(SecretSkin_sha512_md, SHA512_DIGEST_LENGTH);
    EVP_MD_meth_set_flags(SecretSkin_sha512_md, 0);
    EVP_MD_meth_set_init(SecretSkin_sha512_md, SecretSkin_sha512_init);
    EVP_MD_meth_set_update(SecretSkin_sha512_md, SecretSkin_sha_update);
    EVP_MD_meth_set_final(SecretSkin_sha512_md, SecretSkin_sha_final);
    EVP_MD_meth_set_flags(SecretSkin_sha512_md, EVP_MD_FLAG_DIGALGID_ABSENT);
    //EVP_MD_meth_set_copy(SecretSkin_sha512_md, SecretSkin_sha1_copy);
    EVP_MD_meth_set_cleanup(SecretSkin_sha512_md, SecretSkin_sha_cleanup);
    EVP_MD_meth_set_input_blocksize(SecretSkin_sha512_md, SHA512_CBLOCK);
    EVP_MD_meth_set_app_datasize(SecretSkin_sha512_md, sizeof(THashInfo));
}

void SecretSkin_load_sha_md()
{
    Loading_SecretSkin_sha_md();
    Loading_SecretSkin_sha224_md();
    Loading_SecretSkin_sha256_md();
    Loading_SecretSkin_sha384_md();
    Loading_SecretSkin_sha512_md();
}

void SecretSkin_free_sha_md()
{
    EVP_MD_meth_free(SecretSkin_sha_md);
    EVP_MD_meth_free(SecretSkin_sha224_md);
    EVP_MD_meth_free(SecretSkin_sha256_md);
    EVP_MD_meth_free(SecretSkin_sha384_md);
    EVP_MD_meth_free(SecretSkin_sha512_md);
}

