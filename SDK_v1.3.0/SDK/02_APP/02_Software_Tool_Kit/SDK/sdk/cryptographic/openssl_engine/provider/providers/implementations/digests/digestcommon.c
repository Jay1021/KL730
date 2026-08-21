/*
 * Copyright 2019-2021 The OpenSSL Project Authors. All Rights Reserved.
 *
 * Licensed under the Apache License 2.0 (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://www.openssl.org/source/license.html
 */

#include <openssl/err.h>
#include <openssl/proverr.h>
#include "prov/digestcommon.h"

int ossl_digest_default_get_params(OSSL_PARAM params[], size_t blksz,
                                   size_t paramsz, unsigned long flags)
{
    OSSL_PARAM *p = NULL;

    p = OSSL_PARAM_locate(params, OSSL_DIGEST_PARAM_BLOCK_SIZE);
    if (p != NULL && !OSSL_PARAM_set_size_t(p, blksz)) {
        ERR_raise(ERR_LIB_PROV, PROV_R_FAILED_TO_SET_PARAMETER);
        return 0;
    }
    p = OSSL_PARAM_locate(params, OSSL_DIGEST_PARAM_SIZE);
    if (p != NULL && !OSSL_PARAM_set_size_t(p, paramsz)) {
        ERR_raise(ERR_LIB_PROV, PROV_R_FAILED_TO_SET_PARAMETER);
        return 0;
    }
    p = OSSL_PARAM_locate(params, OSSL_DIGEST_PARAM_XOF);
    if (p != NULL
        && !OSSL_PARAM_set_int(p, (flags & PROV_DIGEST_FLAG_XOF) != 0)) {
        ERR_raise(ERR_LIB_PROV, PROV_R_FAILED_TO_SET_PARAMETER);
        return 0;
    }
    p = OSSL_PARAM_locate(params, OSSL_DIGEST_PARAM_ALGID_ABSENT);
    if (p != NULL
        && !OSSL_PARAM_set_int(p, (flags & PROV_DIGEST_FLAG_ALGID_ABSENT) != 0)) {
        ERR_raise(ERR_LIB_PROV, PROV_R_FAILED_TO_SET_PARAMETER);
        return 0;
    }
    return 1;
}

int sha1_Init_hw(SHA_HW_CTX *c)
{
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SHA1;
        InitOpt.dwBlockSize = SHA_CBLOCK;

        c->ptDceHandle = VMF_DCE_Init(&InitOpt);
        if ( unlikely (NULL == c->ptDceHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, InitOpt.eAlgorithm, InitOpt.dwBlockSize);
            break;
        }
        ok = 1;
    } while (0);

    return ok;
}

int sha1_update_hw(SHA_HW_CTX *c, const void *data, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=len, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    dwDstDataSize = SHA_DIGEST_LENGTH;
    dwBlockSize = SHA_CBLOCK;

    if (len <= 0) {
        return (len == 0);
    } else if ((dwInputSz+c->dwBuffUsedLen) < dwBlockSize) {
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwInputSz);
        c->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+c->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    if(dwNewBuffSz == 0) {
        dwNewBuffSz = dwBlockSize;
    }
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && c->dwBuffUsedLen != 0) {
        unsigned int dwPaddingSize = dwBlockSize - c->dwBuffUsedLen;
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwPaddingSize);
        c->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = c->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }
        c->dwHasHashedLen += dwBlockSize;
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

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        c->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(c->abyBuff, pbyIn, dwNewBuffSz);
        c->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

int sha1_final_hw(unsigned char *md, SHA_HW_CTX *c)
{
    VMF_DCE_STATE_T tDCEState;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        dwDstDataSize = SHA_DIGEST_LENGTH;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (c->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = c->abyBuff;
            tDCEState.dwSrcDataSize = c->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("%s: VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__);
            break;
        }

        if (*tDCEState.pdwDstDataSize != SHA_DIGEST_LENGTH) {
            printf("%s: Md message size is not equal %u\n",
                    __func__, SHA224_DIGEST_LENGTH);
            break;
        }

        c->dwHasHashedLen += c->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

int sha1_Release_hw(SHA_HW_CTX *c)
{
    if (c->ptDceHandle != NULL)
    {
        VMF_DCE_Release(c->ptDceHandle);
    }
    return 1;
}

int sha224_Init_hw(SHA_HW_CTX *c)
{
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SHA224;
        InitOpt.dwBlockSize = SHA_CBLOCK;

        c->ptDceHandle = VMF_DCE_Init(&InitOpt);
        if ( unlikely (NULL == c->ptDceHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, InitOpt.eAlgorithm, InitOpt.dwBlockSize);
            break;
        }
        ok = 1;
    } while (0);

    return ok;
}

int sha224_update_hw(SHA_HW_CTX *c, const void *data, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=len, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    dwDstDataSize = SHA224_DIGEST_LENGTH;
    dwBlockSize = SHA_CBLOCK;

    if (len <= 0) {
        return (len == 0);
    } else if ((dwInputSz+c->dwBuffUsedLen) < dwBlockSize) {
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwInputSz);
        c->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+c->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    if(dwNewBuffSz == 0) {
        dwNewBuffSz = dwBlockSize;
    }
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && c->dwBuffUsedLen != 0) {
        unsigned int dwPaddingSize = dwBlockSize - c->dwBuffUsedLen;
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwPaddingSize);
        c->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = c->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }
        c->dwHasHashedLen += dwBlockSize;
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

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        c->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(c->abyBuff, pbyIn, dwNewBuffSz);
        c->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

int sha224_final_hw(unsigned char *md, SHA_HW_CTX *c)
{
    VMF_DCE_STATE_T tDCEState;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        dwDstDataSize = SHA224_DIGEST_LENGTH;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (c->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = c->abyBuff;
            tDCEState.dwSrcDataSize = c->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("%s: VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__);
            break;
        }

        if (*tDCEState.pdwDstDataSize != SHA224_DIGEST_LENGTH) {
            printf("%s: Md message size is not equal %u\n",
                    __func__, SHA224_DIGEST_LENGTH);
            break;
        }

        c->dwHasHashedLen += c->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

int sha224_Release_hw(SHA_HW_CTX *c)
{
    if (c->ptDceHandle != NULL)
    {
        VMF_DCE_Release(c->ptDceHandle);
    }
    return 1;
}

int sha256_Init_hw(SHA_HW_CTX *c)
{
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SHA256;
        InitOpt.dwBlockSize = SHA_CBLOCK;

        c->ptDceHandle = VMF_DCE_Init(&InitOpt);
        if ( unlikely (NULL == c->ptDceHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, InitOpt.eAlgorithm, InitOpt.dwBlockSize);
            break;
        }
        ok = 1;
    } while (0);

    return ok;
}

int sha256_update_hw(SHA_HW_CTX *c, const void *data, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=len, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    dwDstDataSize = SHA256_DIGEST_LENGTH;
    dwBlockSize = SHA_CBLOCK;

    if (len <= 0) {
        return (len == 0);
    } else if ((dwInputSz+c->dwBuffUsedLen) < dwBlockSize) {
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwInputSz);
        c->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+c->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    if(dwNewBuffSz == 0) {
        dwNewBuffSz = dwBlockSize;
    }
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && c->dwBuffUsedLen != 0) {
        unsigned int dwPaddingSize = dwBlockSize - c->dwBuffUsedLen;
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwPaddingSize);
        c->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = c->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }
        c->dwHasHashedLen += dwBlockSize;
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

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        c->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(c->abyBuff, pbyIn, dwNewBuffSz);
        c->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

int sha256_final_hw(unsigned char *md, SHA_HW_CTX *c)
{
    VMF_DCE_STATE_T tDCEState;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        dwDstDataSize = SHA256_DIGEST_LENGTH;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (c->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = c->abyBuff;
            tDCEState.dwSrcDataSize = c->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("%s: VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__);
            break;
        }

        if (*tDCEState.pdwDstDataSize != SHA256_DIGEST_LENGTH) {
            printf("%s: Md message size is not equal %u\n",
                    __func__, SHA256_DIGEST_LENGTH);
            break;
        }

        c->dwHasHashedLen += c->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

int sha256_Release_hw(SHA_HW_CTX *c)
{
    if (c->ptDceHandle != NULL)
    {
        VMF_DCE_Release(c->ptDceHandle);
    }
    return 1;
}

int sha384_Init_hw(SHA_HW_CTX *c)
{
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SHA384;
        InitOpt.dwBlockSize = SHA512_CBLOCK;

        c->ptDceHandle = VMF_DCE_Init(&InitOpt);
        if ( unlikely (NULL == c->ptDceHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, InitOpt.eAlgorithm, InitOpt.dwBlockSize);
            break;
        }
        ok = 1;
    } while (0);

    return ok;
}

int sha384_update_hw(SHA_HW_CTX *c, const void *data, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=len, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    dwDstDataSize = SHA384_DIGEST_LENGTH;
    dwBlockSize = SHA512_CBLOCK;

    if (len <= 0) {
        return (len == 0);
    } else if ((dwInputSz+c->dwBuffUsedLen) < dwBlockSize) {
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwInputSz);
        c->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+c->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    if(dwNewBuffSz == 0) {
        dwNewBuffSz = dwBlockSize;
    }
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && c->dwBuffUsedLen != 0) {
        unsigned int dwPaddingSize = dwBlockSize - c->dwBuffUsedLen;
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwPaddingSize);
        c->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = c->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }
        c->dwHasHashedLen += dwBlockSize;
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

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        c->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(c->abyBuff, pbyIn, dwNewBuffSz);
        c->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

int sha384_final_hw(unsigned char *md, SHA_HW_CTX *c)
{
    VMF_DCE_STATE_T tDCEState;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        dwDstDataSize = SHA384_DIGEST_LENGTH;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (c->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = c->abyBuff;
            tDCEState.dwSrcDataSize = c->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("%s: VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__);
            break;
        }

        if (*tDCEState.pdwDstDataSize != SHA384_DIGEST_LENGTH) {
            printf("%s: Md message size is not equal %u\n",
                    __func__, SHA384_DIGEST_LENGTH);
            break;
        }

        c->dwHasHashedLen += c->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

int sha384_Release_hw(SHA_HW_CTX *c)
{
    if (c->ptDceHandle != NULL)
    {
        VMF_DCE_Release(c->ptDceHandle);
    }
    return 1;
}

int sha512_Init_hw(SHA_HW_CTX *c)
{
    VMF_DCE_INITOPT_T   InitOpt;
    int ok = 0;

    memset(&InitOpt, 0, sizeof(InitOpt));

    do {
        InitOpt.eOpMode = VMF_DCE_OP_HASH;
        InitOpt.eAlgorithm = VMF_SYM_ALGO_HASH_SHA512;
        InitOpt.dwBlockSize = SHA512_CBLOCK;

        c->ptDceHandle = VMF_DCE_Init(&InitOpt);
        if ( unlikely (NULL == c->ptDceHandle) ) {
            printf("%s(eAlgorithm=%d, dwBlockSize=%u): VMF_DCE_Init fail!\n", 
                    __func__, InitOpt.eAlgorithm, InitOpt.dwBlockSize);
            break;
        }
        ok = 1;
    } while (0);

    return ok;
}

int sha512_update_hw(SHA_HW_CTX *c, const void *data, size_t len)
{
    VMF_DCE_STATE_T     tDCEState;
    unsigned int        dwLeftSz, dwInputSz=len, dwNewBuffSz, dwBlockSize=0;
    size_t                  dwDstDataSize = 0;
    const unsigned char *pbyIn=data;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    dwDstDataSize = SHA512_DIGEST_LENGTH;
    dwBlockSize = SHA512_CBLOCK;

    if (len <= 0) {
        return (len == 0);
    } else if ((dwInputSz+c->dwBuffUsedLen) < dwBlockSize) {
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwInputSz);
        c->dwBuffUsedLen += dwInputSz;

        return 1;
    }

    dwLeftSz = dwInputSz+c->dwBuffUsedLen;
    dwNewBuffSz = dwLeftSz & (dwBlockSize-1);
    if(dwNewBuffSz == 0) {
        dwNewBuffSz = dwBlockSize;
    }
    dwLeftSz -= dwNewBuffSz;

    /*Padding remain data to block size and process it*/
    if (dwLeftSz > 0 && c->dwBuffUsedLen != 0) {
        unsigned int dwPaddingSize = dwBlockSize - c->dwBuffUsedLen;
        memcpy(c->abyBuff + c->dwBuffUsedLen, pbyIn, dwPaddingSize);
        c->dwBuffUsedLen = 0;
        pbyIn += dwPaddingSize;
        dwLeftSz -= dwBlockSize;

        tDCEState.pbySrcData = c->abyBuff;
        tDCEState.dwSrcDataSize = dwBlockSize;
        tDCEState.pdwDstDataSize = &dwDstDataSize;
        tDCEState.pbyDstData = calloc(1, *tDCEState.pdwDstDataSize);
        tDCEState.bHashIsFinal = 0;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }
        c->dwHasHashedLen += dwBlockSize;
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

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("[%s:%s:%d] VMF_DCE_HASH_ProcessOneFrame fail!\n", __func__, __FILE__, __LINE__);
            free(tDCEState.pbyDstData);
            return 0;
        }

        c->dwHasHashedLen += dwInputSz;
    }

    if (dwNewBuffSz > 0) {
        memcpy(c->abyBuff, pbyIn, dwNewBuffSz);
        c->dwBuffUsedLen = dwNewBuffSz;
    }

    free(tDCEState.pbyDstData);

    return 1;
}

int sha512_final_hw(unsigned char *md, SHA_HW_CTX *c)
{
    VMF_DCE_STATE_T tDCEState;
    size_t          dwDstDataSize = 0;
    int             ok = 0;

    memset(&tDCEState, 0, sizeof(VMF_DCE_STATE_T));

    do {
        dwDstDataSize = SHA512_DIGEST_LENGTH;

        tDCEState.pbyDstData = md;
        tDCEState.pdwDstDataSize = &dwDstDataSize;

        if (c->dwBuffUsedLen != 0) {
            tDCEState.pbySrcData = c->abyBuff;
            tDCEState.dwSrcDataSize = c->dwBuffUsedLen;
        }
        tDCEState.bHashIsFinal = 1;

        if (0 != VMF_DCE_ProcessOneFrame(c->ptDceHandle, &tDCEState)) {
            printf("%s: VMF_DCE_HASH_ProcessOneFrame fail!\n", 
                    __func__);
            break;
        }

        if (*tDCEState.pdwDstDataSize != SHA512_DIGEST_LENGTH) {
            printf("%s: Md message size is not equal %u\n",
                    __func__, SHA512_DIGEST_LENGTH);
            break;
        }

        c->dwHasHashedLen += c->dwBuffUsedLen;
        ok = 1;
    }while (0);

    return ok;
}

int sha512_Release_hw(SHA_HW_CTX *c)
{
    if (c->ptDceHandle != NULL)
    {
        VMF_DCE_Release(c->ptDceHandle);
    }
    return 1;
}

static const OSSL_PARAM digest_default_known_gettable_params[] = {
    OSSL_PARAM_size_t(OSSL_DIGEST_PARAM_BLOCK_SIZE, NULL),
    OSSL_PARAM_size_t(OSSL_DIGEST_PARAM_SIZE, NULL),
    OSSL_PARAM_int(OSSL_DIGEST_PARAM_XOF, NULL),
    OSSL_PARAM_int(OSSL_DIGEST_PARAM_ALGID_ABSENT, NULL),
    OSSL_PARAM_END
};
const OSSL_PARAM *ossl_digest_default_gettable_params(void *provctx)
{
    return digest_default_known_gettable_params;
}
