#include <string.h>
#include "SecretSkin_Rsa.h"


/* Size of an SSL signature: MD5+SHA1 */
#define SSL_SIG_LENGTH  36

EVP_PKEY_METHOD *SecretSkin_rsa_md = NULL;

#if 0
static int rsa_enc_dec(int flen, const unsigned char *from,
                          unsigned char *to, RSA *rsa, int padding,
                          VMF_RSA_OP_MODE eOpMode)
{
    TRSAInfo *ptRSAInfo = NULL;
    VMF_RSA_HANDLE_T *ptHandle = NULL;
    uint8_t *Modulus_p = NULL;
    uint8_t *PublicExponent_p = NULL, *PrivateExponent_p = NULL;
    VMF_RSA_STATE_T tState;
    int ModulusBits = 0, ModulusBytes = 0;
    int PublicExponentBytes = 0, PrivateExponentBytes = 0;
    int ok = 0;

    memset(&tState, 0, sizeof(VMF_RSA_STATE_T));
    tState.eOpMode = eOpMode;

    do {
        ptRSAInfo = (TRSAInfo *)RSA_meth_get0_app_data(RSA_PKCS1_OpenSSL());

        if( unlikely( (NULL == from) || (NULL == to) ||
                       (NULL == rsa) ||
                       (NULL == ptRSAInfo) ) ) {
            printf("%s(): Inputs error (eOpMode = %d)!\n", __func__, eOpMode);
            break;
        }

        ptHandle = ptRSAInfo->ptHandle;

        ModulusBits = BN_num_bits(RSA_get0_n(rsa));
        ModulusBytes = BN_num_bytes(RSA_get0_n(rsa));
        if (eOpMode == VMF_RSA_PUB_ENC) {
            PublicExponentBytes = BN_num_bytes(RSA_get0_e(rsa));
            PublicExponent_p = (uint8_t *)calloc(1, PublicExponentBytes);
        } else if (eOpMode == VMF_RSA_PRI_DEC) {
            PrivateExponentBytes = BN_num_bytes(RSA_get0_d(rsa));
            PrivateExponent_p = (uint8_t *)calloc(1, PrivateExponentBytes);
        }
        Modulus_p = (uint8_t *)calloc(1, ModulusBytes);

        if( unlikely( (NULL == Modulus_p) /* ||
                       (NULL == PublicExponent_p)||
                       (NULL == PrivateExponent_p)*/ ) ) {
            printf("%s(): Inputs error!\n", __func__);
            break;
        }

        if (padding == RSA_PKCS1_PADDING) {
            tState.ePadMode = VMF_RSA_PKCS1V15;

            tState.Data.tPKCS1V15.dwModulusBits = ModulusBits;
            tState.Data.tPKCS1V15.dwHashBits = 256;//SHA_DIGEST_LENGTH<<3;
            tState.Data.tPKCS1V15.tKey.dwModulusBytes = ModulusBytes;
            tState.Data.tPKCS1V15.tKey.pbyModulus = Modulus_p;
            BN_bn2bin(RSA_get0_n(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyModulus));

            if (eOpMode == VMF_RSA_PUB_ENC) {
                tState.Data.tPKCS1V15.tKey.dwPublicExponentBytes = PublicExponentBytes;
                tState.Data.tPKCS1V15.tKey.pbyPublicExponent = PublicExponent_p;
                BN_bn2bin(RSA_get0_e(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPublicExponent));
            } else if (eOpMode == VMF_RSA_PRI_DEC) {
                tState.Data.tPKCS1V15.tKey.dwPrivateExponentBytes = PrivateExponentBytes;
                tState.Data.tPKCS1V15.tKey.pbyPrivateExponent = PrivateExponent_p;
                BN_bn2bin(RSA_get0_d(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPrivateExponent));
            }

            tState.Data.tPKCS1V15.pbyPlainData = (uint8_t *)from;
            tState.Data.tPKCS1V15.dwPlainDataBytes = flen;
            tState.Data.tPKCS1V15.pbyWrappedData = to;
            tState.Data.tPKCS1V15.dwWrappedDataBytes = tState.Data.tPKCS1V15.tKey.dwModulusBytes;

            if ( 0 != VMF_RSA_ProcessOneFrame(ptHandle, &tState) ) {
                printf("%s(): VMF_RSA_ProcessOneFrame() error!\n", __func__);
                break;
            }

            ok = tState.Data.tPKCS1V15.dwWrappedDataBytes;
        } else if (padding == RSA_PKCS1_OAEP_PADDING) {
            tState.ePadMode = VMF_RSA_OAEP;

            tState.Data.tOAEP.dwModulusBits = ModulusBits;
            tState.Data.tOAEP.tKey.dwModulusBytes = ModulusBytes;
            tState.Data.tOAEP.tKey.pbyModulus = Modulus_p;
            BN_bn2bin(RSA_get0_n(rsa), sfzutf_discard_const(tState.Data.tOAEP.tKey.pbyModulus));

            tState.Data.tOAEP.tKey.dwPublicExponentBytes = PublicExponentBytes;
            tState.Data.tOAEP.tKey.pbyPublicExponent = PublicExponent_p;
            BN_bn2bin(RSA_get0_e(rsa), sfzutf_discard_const(tState.Data.tOAEP.tKey.pbyPublicExponent));

            tState.Data.tOAEP.tKey.dwPrivateExponentBytes = PrivateExponentBytes;
            tState.Data.tOAEP.tKey.pbyPrivateExponent = PrivateExponent_p;
            BN_bn2bin(RSA_get0_d(rsa), sfzutf_discard_const(tState.Data.tOAEP.tKey.pbyPrivateExponent));

            tState.Data.tOAEP.pbyPlainData = (uint8_t *)from;
            tState.Data.tOAEP.dwPlainDataBytes = flen;
            tState.Data.tOAEP.pbyWrappedData = to;
            tState.Data.tOAEP.dwWrappedDataBytes = tState.Data.tOAEP.tKey.dwModulusBytes;
            tState.Data.tOAEP.pbyAdditionalInput = NULL;
            tState.Data.tOAEP.dwAdditionalInputBytes = 0;
            tState.Data.tOAEP.pbyAdditionalInputHash = NULL;
            tState.Data.tOAEP.dwAdditionalInputHashBytes = 0;

            if ( 0 != VMF_RSA_ProcessOneFrame(ptHandle, &tState) ) {
                printf("%s(): VMF_RSA_ProcessOneFrame() error!\n", __func__);
                break;
            }

            ok = 1;
        } 
        else {
            switch(eOpMode) {
                case VMF_RSA_PUB_ENC:
                    ok = RSA_meth_get_pub_enc(RSA_PKCS1_OpenSSL())
                                                (flen, from, to, rsa, padding);
                    break;
                case VMF_RSA_PUB_DEC:
                    ok = RSA_meth_get_pub_dec(RSA_PKCS1_OpenSSL())
                                                (flen, from, to, rsa, padding);
                    break;
                case VMF_RSA_PRI_ENC:
                    ok = RSA_meth_get_priv_enc(RSA_PKCS1_OpenSSL())
                                                (flen, from, to, rsa, padding);           
                    break;
                case VMF_RSA_PRI_DEC:
                    ok = RSA_meth_get_priv_dec(RSA_PKCS1_OpenSSL())
                                                 (flen, from, to, rsa, padding);
                    break;
                default:
                    printf("%s(): eOpMode(%d) error!\n", __func__, eOpMode);
                    break;
            }
        }
    }while (0);

    free(Modulus_p);
    free(PublicExponent_p);
    free(PrivateExponent_p);

    return ok;
}

int SecretSkin_rsa_pub_enc(int flen, const unsigned char *from,
                           unsigned char *to, RSA *rsa, int padding)
{
    return rsa_enc_dec(flen, from, to, rsa, padding, VMF_RSA_PUB_ENC);
}

int SecretSkin_rsa_pub_dec(int flen, const unsigned char *from,
                           unsigned char *to, RSA *rsa, int padding)
{
    return rsa_enc_dec(flen, from, to, rsa, padding, VMF_RSA_PUB_DEC);
}

int SecretSkin_rsa_pri_enc(int flen, const unsigned char *from,
                           unsigned char *to, RSA *rsa, int padding)
{
    /*
        OAEP not support signature = private enc
        https://crypto.stackexchange.com/questions/29354/why-not-use-oaep-for-signatures
    */
    return rsa_enc_dec(flen, from, to, rsa, padding, VMF_RSA_PRI_ENC);
}

int SecretSkin_rsa_pri_dec(int flen, const unsigned char *from,
                           unsigned char *to, RSA *rsa, int padding)
{
    return rsa_enc_dec(flen, from, to, rsa, padding, VMF_RSA_PRI_DEC);
}
#endif

#if 0
int SecretSkin_rsa_sign(int type, const unsigned char *m, unsigned int m_len,
                        unsigned char *sigret, unsigned int *siglen,const RSA *rsa)
{
    int encrypt_len, encoded_len = 0, ret = 0;
    const unsigned char *encoded = NULL;

    /* Compute the encoded digest. */
    if (type == NID_md5_sha1) {
        /*
         * NID_md5_sha1 corresponds to the MD5/SHA1 combination in TLS 1.1 and
         * earlier. It has no DigestInfo wrapper but otherwise is
         * RSASSA-PKCS1-v1_5.
         */
        if (m_len != SSL_SIG_LENGTH) {
            RSAerr(RSA_F_RSA_SIGN, RSA_R_INVALID_MESSAGE_LENGTH);
            return 0;
        }
        encoded_len = SSL_SIG_LENGTH;
        encoded = m;
    } else {
        /*
        if (!encode_pkcs1(&tmps, &encoded_len, type, m, m_len))
            goto err;
        encoded = tmps;
        */
        TRSAInfo*   ptRSAInfo = (TRSAInfo *)RSA_meth_get0_app_data(RSA_PKCS1_OpenSSL());
        VMF_RSA_HANDLE_T* ptHandle = ptRSAInfo->ptHandle;
        VMF_RSA_STATE_T tState;
        tState.eOpMode = VMF_RSA_SIGN;
        int ModulusBits = BN_num_bits(RSA_get0_n(rsa));
        int ModulusBytes = BN_num_bytes(RSA_get0_n(rsa));
        uint8_t * Modulus_p = (uint8_t *)calloc(1, ModulusBytes);
        int PublicExponentBytes = BN_num_bytes(RSA_get0_e(rsa));
        uint8_t * PublicExponent_p = (uint8_t *)calloc(1, PublicExponentBytes);
        int PrivateExponentBytes = BN_num_bytes(RSA_get0_d(rsa));
        uint8_t * PrivateExponent_p = (uint8_t *)calloc(1, PrivateExponentBytes);

        memset(&tState, 0, sizeof(VMF_RSA_STATE_T));

        tState.ePadMode = VMF_RSA_PKCS1V15;

        tState.Data.tPKCS1V15.dwModulusBits = ModulusBits;
        tState.Data.tPKCS1V15.tKey.dwModulusBytes = ModulusBytes;
        tState.Data.tPKCS1V15.tKey.pbyModulus = Modulus_p;
        BN_bn2bin(RSA_get0_n(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyModulus));

        tState.Data.tPKCS1V15.tKey.dwPublicExponentBytes = PublicExponentBytes;
        tState.Data.tPKCS1V15.tKey.pbyPublicExponent = PublicExponent_p;
        BN_bn2bin(RSA_get0_e(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPublicExponent));

        tState.Data.tPKCS1V15.tKey.dwPrivateExponentBytes = PrivateExponentBytes;
        tState.Data.tPKCS1V15.tKey.pbyPrivateExponent = PrivateExponent_p;
        BN_bn2bin(RSA_get0_d(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPrivateExponent));

        if (type == NID_sha1) {
            tState.Data.tPKCS1V15.dwHashBits = SHA_DIGEST_LENGTH<<3;
        } else if (type == NID_sha224) {
            tState.Data.tPKCS1V15.dwHashBits = SHA224_DIGEST_LENGTH<<3;
        } else if (type == NID_sha256) {
            tState.Data.tPKCS1V15.dwHashBits = SHA256_DIGEST_LENGTH<<3;
        } else if (type == NID_sha384) {
            tState.Data.tPKCS1V15.dwHashBits = SHA384_DIGEST_LENGTH<<3;
        } else if (type == NID_sha512) {
            tState.Data.tPKCS1V15.dwHashBits = SHA512_DIGEST_LENGTH<<3;
        } else {
            printf("Unsupport hash mode %d", type);
            goto err;
        }

        tState.Data.tPKCS1V15.pbyPlainData = (uint8_t *)m;
        tState.Data.tPKCS1V15.dwPlainDataBytes = m_len;
        tState.Data.tPKCS1V15.pbyWrappedData = sigret;
        tState.Data.tPKCS1V15.dwWrappedDataBytes = ModulusBytes;
        *siglen = ModulusBytes;

        ret = VMF_RSA_ProcessOneFrame(ptHandle, &tState);
        free(Modulus_p);
        free(PublicExponent_p);
        free(PrivateExponent_p);
        
        ret = !ret;

        return ret;
    }

    if (encoded_len > RSA_size(rsa) - RSA_PKCS1_PADDING_SIZE) {
        RSAerr(RSA_F_RSA_SIGN, RSA_R_DIGEST_TOO_BIG_FOR_RSA_KEY);
        goto err;
    }
    encrypt_len = SecretSkin_rsa_pri_enc(encoded_len, encoded, sigret, (RSA *)rsa,
                                         RSA_PKCS1_PADDING);
    if (encrypt_len <= 0)
        goto err;

    *siglen = encrypt_len;
    ret = 1;

err:
    return ret;
}

/*
* int_rsa_verify verifies an RSA signature in |sigbuf| using |rsa|. It may be
* called in two modes. If |rm| is NULL, it verifies the signature for digest
* |m|. Otherwise, it recovers the digest from the signature, writing the digest
* to |rm| and the length to |*prm_len|. |type| is the NID of the digest
* algorithm to use. It returns one on successful verification and zero
* otherwise.
*/
int int_rsa_verify(int type, const unsigned char *m, unsigned int m_len,
                   unsigned char *rm, size_t *prm_len,
                   const unsigned char *sigbuf, size_t siglen, const RSA *rsa)
{
    int decrypt_len, ret = 0, encoded_len = 0;
    unsigned char *decrypt_buf = NULL, *encoded = NULL;

    if (siglen != (size_t)RSA_size(rsa)) {
        RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_WRONG_SIGNATURE_LENGTH);
        return 0;
    }

    /* Recover the encoded digest. */
    decrypt_buf = OPENSSL_malloc(siglen);
    if (decrypt_buf == NULL) {
        RSAerr(RSA_F_INT_RSA_VERIFY, ERR_R_MALLOC_FAILURE);
        goto err;
    }

    decrypt_len = SecretSkin_rsa_pub_dec((int)siglen, sigbuf, decrypt_buf, (RSA *)rsa,
                                         RSA_PKCS1_PADDING);
    if (decrypt_len <= 0)
        goto err;

    if (type == NID_md5_sha1) {
        /*
         * NID_md5_sha1 corresponds to the MD5/SHA1 combination in TLS 1.1 and
         * earlier. It has no DigestInfo wrapper but otherwise is
         * RSASSA-PKCS1-v1_5.
         */
        if (decrypt_len != SSL_SIG_LENGTH) {
            RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_BAD_SIGNATURE);
            goto err;
        }

        if (rm != NULL) {
            memcpy(rm, decrypt_buf, SSL_SIG_LENGTH);
            *prm_len = SSL_SIG_LENGTH;
        } else {
            if (m_len != SSL_SIG_LENGTH) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_INVALID_MESSAGE_LENGTH);
                goto err;
            }

            if (memcmp(decrypt_buf, m, SSL_SIG_LENGTH) != 0) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_BAD_SIGNATURE);
                goto err;
            }
        }
    } else if (type == NID_mdc2 && decrypt_len == 2 + 16
               && decrypt_buf[0] == 0x04 && decrypt_buf[1] == 0x10) {
        /*
         * Oddball MDC2 case: signature can be OCTET STRING. check for correct
         * tag and length octets.
         */
        if (rm != NULL) {
            memcpy(rm, decrypt_buf + 2, 16);
            *prm_len = 16;
        } else {
            if (m_len != 16) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_INVALID_MESSAGE_LENGTH);
                goto err;
            }

            if (memcmp(m, decrypt_buf + 2, 16) != 0) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_BAD_SIGNATURE);
                goto err;
            }
        }
    } else {
        /*
         * If recovering the digest, extract a digest-sized output from the end
         * of |decrypt_buf| for |encode_pkcs1|, then compare the decryption
         * output as in a standard verification.
         */
        if (rm != NULL) {
            const EVP_MD *md = EVP_get_digestbynid(type);
            if (md == NULL) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_UNKNOWN_ALGORITHM_TYPE);
                goto err;
            }

            m_len = EVP_MD_size(md);
            if (m_len > (size_t)decrypt_len) {
                RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_INVALID_DIGEST_LENGTH);
                goto err;
            }

            memcpy(rm, decrypt_buf + decrypt_len - m_len, m_len);
            *prm_len = m_len;
            //m = decrypt_buf + decrypt_len - m_len;
        }

#if 0
        /* Construct the encoded digest and ensure it matches. */
        if (!encode_pkcs1(&encoded, &encoded_len, type, m, m_len))
            goto err;

        if (encoded_len != decrypt_len
            || memcmp(encoded, decrypt_buf, encoded_len) != 0) {
            RSAerr(RSA_F_INT_RSA_VERIFY, RSA_R_BAD_SIGNATURE);
            goto err;
        }
#else
        TRSAInfo*   ptRSAInfo = (TRSAInfo *)RSA_meth_get0_app_data(RSA_PKCS1_OpenSSL());
        VMF_RSA_HANDLE_T* ptHandle = ptRSAInfo->ptHandle;
        VMF_RSA_STATE_T tState;
        tState.eOpMode = VMF_RSA_VERIFY;
        int ModulusBits = BN_num_bits(RSA_get0_n(rsa));
        int ModulusBytes = BN_num_bytes(RSA_get0_n(rsa));
        uint8_t * Modulus_p = (uint8_t *)calloc(1, ModulusBytes);
        int PublicExponentBytes = BN_num_bytes(RSA_get0_e(rsa));
        uint8_t * PublicExponent_p = (uint8_t *)calloc(1, PublicExponentBytes);
        int PrivateExponentBytes = BN_num_bytes(RSA_get0_d(rsa));
        uint8_t * PrivateExponent_p = (uint8_t *)calloc(1, PrivateExponentBytes);

        memset(&tState, 0, sizeof(VMF_RSA_STATE_T));

        tState.ePadMode = VMF_RSA_PKCS1V15;

        tState.Data.tPKCS1V15.dwModulusBits = ModulusBits;
        tState.Data.tPKCS1V15.tKey.dwModulusBytes = ModulusBytes;
        tState.Data.tPKCS1V15.tKey.pbyModulus = Modulus_p;
        BN_bn2bin(RSA_get0_n(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyModulus));

        tState.Data.tPKCS1V15.tKey.dwPublicExponentBytes = PublicExponentBytes;
        tState.Data.tPKCS1V15.tKey.pbyPublicExponent = PublicExponent_p;
        BN_bn2bin(RSA_get0_e(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPublicExponent));

        tState.Data.tPKCS1V15.tKey.dwPrivateExponentBytes = PrivateExponentBytes;
        tState.Data.tPKCS1V15.tKey.pbyPrivateExponent = PrivateExponent_p;
        BN_bn2bin(RSA_get0_d(rsa), sfzutf_discard_const(tState.Data.tPKCS1V15.tKey.pbyPrivateExponent));

        if (type == NID_sha1) {
            tState.Data.tPKCS1V15.dwHashBits = SHA_DIGEST_LENGTH<<3;
        } else if (type == NID_sha224) {
            tState.Data.tPKCS1V15.dwHashBits = SHA224_DIGEST_LENGTH<<3;
        } else if (type == NID_sha256) {
            tState.Data.tPKCS1V15.dwHashBits = SHA256_DIGEST_LENGTH<<3;
        } else if (type == NID_sha384) {
            tState.Data.tPKCS1V15.dwHashBits = SHA384_DIGEST_LENGTH<<3;
        } else if (type == NID_sha512) {
            tState.Data.tPKCS1V15.dwHashBits = SHA512_DIGEST_LENGTH<<3;
        } else {
            printf("Unsupport hash mode %d", type);
            goto err;
        }

        tState.Data.tPKCS1V15.pbyPlainData = (uint8_t *)m;
        tState.Data.tPKCS1V15.dwPlainDataBytes = m_len;
        tState.Data.tPKCS1V15.pbyWrappedData = (uint8_t *)sigbuf;
        tState.Data.tPKCS1V15.dwWrappedDataBytes = siglen;
        //*siglen = ModulusBytes;

        ret = VMF_RSA_ProcessOneFrame(ptHandle, &tState);
        free(Modulus_p);
        free(PublicExponent_p);
        free(PrivateExponent_p);

        ret = !ret;

        if (ret != 1)
            goto err;
#endif
    
        /* Output the recovered digest. */
        if (rm != NULL) {
            memcpy(rm, m, m_len);
            *prm_len = m_len;
        }
    }

    ret = 1;

err:
    OPENSSL_clear_free(encoded, (size_t)encoded_len);
    OPENSSL_clear_free(decrypt_buf, siglen);
    return ret;
}

int SecretSkin_rsa_verify(int type, const unsigned char *m, unsigned int m_len,
                          const unsigned char *sigbuf, unsigned int siglen, const RSA *rsa)
{

    return int_rsa_verify(type, m, m_len, NULL, NULL, sigbuf, siglen, rsa);
}

int SecretSkin_rsa_mod_exp(BIGNUM *r0, const BIGNUM *I, RSA *rsa, BN_CTX *ctx)
{
    return RSA_meth_get_mod_exp(RSA_PKCS1_OpenSSL())(r0, I, rsa, ctx);
}
#endif
int SecretSkin_rsa_init(EVP_PKEY_CTX *ctx)
{
    TRSAInfo *ptRSAInfo = NULL;
    int ret = 0;

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            ptRSAInfo = (TRSAInfo *)calloc(1, sizeof(TRSAInfo));
            if (ptRSAInfo == NULL) {
                printf("%s():out of memory!\n", __func__);
                break;
            }
            EVP_PKEY_CTX_set_data(ctx, ptRSAInfo);
        }

        if( (ptRSAInfo->ptHandle = VMF_RSA_Init()) == NULL) {
            printf("[%s:%s:%u] VMF_RSA_Init failed.\n", __func__, __FILE__, __LINE__);
            break;
        }

        memset(&(ptRSAInfo->tRsaPkeyCtx), 0, sizeof(ptRSAInfo->tRsaPkeyCtx));

        ret = 1;
    } while(0);

    if (!ret) {
        EVP_PKEY_CTX_set_data(ctx, NULL);
        free(ptRSAInfo);
    }

    return ret;
}

int SecretSkin_rsa_encrypt(EVP_PKEY_CTX *ctx, unsigned char *out, size_t *outlen, const unsigned char *in, size_t inlen)
{
    VMF_RSA_STATE_T tRSAState;
    TRSAInfo *ptRSAInfo = NULL;
    VMF_RSA_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    RSA *pRSAKey = NULL;
    BN_CTX *pBNCtx = NULL;
    const BIGNUM *pBnN = NULL, *pBnE = NULL, *pBnD = NULL;
    int iPaddingMode = 0;
    int ret = 0;

    memset(&tRSAState, 0, sizeof(VMF_RSA_STATE_T));

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
            return 0;
        }

        if((outlen == NULL) ||
            (in == NULL) || (inlen == 0)) {
            printf("%s(): Input error!\n", __func__);
            return 0;
        }

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if((pRSAKey = (RSA*)EVP_PKEY_get1_RSA(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if(out == NULL && outlen != NULL) {
            *outlen = EVP_PKEY_size(pKey);
            return 1;
        }

        pBNCtx = BN_CTX_new();
        BN_CTX_start(pBNCtx);
        pBnN= BN_CTX_get(pBNCtx);
        pBnE = BN_CTX_get(pBNCtx);
        pBnD = BN_CTX_get(pBNCtx);
        if (pBnN == NULL || pBnE == NULL || pBnD == NULL) {
            printf("%s(): Initialize n or e or d failed!\n", __func__);
            break;
        }

        RSA_get0_key(pRSAKey, &pBnN, &pBnE, &pBnD);

        EVP_PKEY_CTX_get_rsa_padding(ctx, &iPaddingMode);

        if(iPaddingMode == RSA_PKCS1_PADDING) {
            tRSAState.Data.tPKCS1V15.tKey.dwKeyNSize = BN_num_bytes(pBnN);
            tRSAState.Data.tPKCS1V15.tKey.dwKeyESize = BN_num_bytes(pBnE);

            tRSAState.Data.tPKCS1V15.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tPKCS1V15.tKey.dwKeyNSize);
            tRSAState.Data.tPKCS1V15.tKey.pbyKeyE = (unsigned char*)calloc(1, tRSAState.Data.tPKCS1V15.tKey.dwKeyESize);

            BN_bn2bin(pBnN, tRSAState.Data.tPKCS1V15.tKey.pbyKeyN);
            BN_bn2bin(pBnE, tRSAState.Data.tPKCS1V15.tKey.pbyKeyE);

            tRSAState.Data.tPKCS1V15.dwModulusBits = BN_num_bits(pBnN);
            tRSAState.Data.tPKCS1V15.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

            tRSAState.Data.tPKCS1V15.dwPlainDataBytes = inlen;
            tRSAState.Data.tPKCS1V15.pbyPlainData = sfzutf_discard_const(in);
            tRSAState.Data.tPKCS1V15.dwWrappedDataBytes = *outlen;
            tRSAState.Data.tPKCS1V15.pbyWrappedData = out;
        } else if (iPaddingMode == RSA_PKCS1_OAEP_PADDING) {
            tRSAState.Data.tOAEP.tKey.dwKeyNSize = BN_num_bytes(pBnN);
            tRSAState.Data.tOAEP.tKey.dwKeyESize = BN_num_bytes(pBnE);

            tRSAState.Data.tOAEP.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tOAEP.tKey.dwKeyNSize);
            tRSAState.Data.tOAEP.tKey.pbyKeyE = (unsigned char*)calloc(1, tRSAState.Data.tOAEP.tKey.dwKeyESize);

            BN_bn2bin(pBnN, tRSAState.Data.tOAEP.tKey.pbyKeyN);
            BN_bn2bin(pBnE, tRSAState.Data.tOAEP.tKey.pbyKeyE);

            tRSAState.Data.tOAEP.dwModulusBits = BN_num_bits(pBnN);
            tRSAState.Data.tOAEP.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

            tRSAState.Data.tOAEP.dwPlainDataBytes = inlen;
            tRSAState.Data.tOAEP.pbyPlainData = sfzutf_discard_const(in);
            tRSAState.Data.tOAEP.dwWrappedDataBytes = *outlen;
            tRSAState.Data.tOAEP.pbyWrappedData = out;
        }

        ptHandle = ptRSAInfo->ptHandle;

        if(ptHandle == NULL) {
            printf("%s(): ptHandle == NULL!\n", __func__);
            return 0;
        }

        if( 0 != VMF_RSA_Encrypt(ptHandle, &tRSAState) ) {
            printf("%s(): VMF_RSA_Encrypt fail!\n", __func__);
            break;
        }

        ret = 1;
    } while(0);

    BN_CTX_end(pBNCtx);
    BN_CTX_free(pBNCtx);

    return ret;
}

int SecretSkin_rsa_decrypt(EVP_PKEY_CTX *ctx, unsigned char *out, size_t *outlen, const unsigned char *in, size_t inlen)
{
    VMF_RSA_STATE_T tRSAState;
    TRSAInfo *ptRSAInfo = NULL;
    VMF_RSA_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    RSA *pRSAKey = NULL;
    BN_CTX *pBNCtx = NULL;
    const BIGNUM *pBnN = NULL, *pBnE = NULL, *pBnD = NULL;
    int iPaddingMode = 0;
    int ret = 0;

    memset(&tRSAState, 0, sizeof(VMF_RSA_STATE_T));

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
            return 0;
        }

        if((outlen == NULL) ||
            (in == NULL) || (inlen == 0)) {
            printf("%s(): Input error!\n", __func__);
            return 0;
        }

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if((pRSAKey = (RSA*)EVP_PKEY_get1_RSA(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        if(out == NULL && outlen != NULL) {
            printf("RSA_size(pRSAKey) = %d\n", RSA_size(pRSAKey));
            *outlen = RSA_size(pRSAKey);
            return 1;
        }

        pBNCtx = BN_CTX_new();
        BN_CTX_start(pBNCtx);
        pBnN= BN_CTX_get(pBNCtx);
        pBnE = BN_CTX_get(pBNCtx);
        pBnD = BN_CTX_get(pBNCtx);
        if (pBnN == NULL || pBnE == NULL || pBnD == NULL) {
            printf("%s(): Initialize n or e or d failed!\n", __func__);
            break;
        }

        RSA_get0_key(pRSAKey, &pBnN, &pBnE, &pBnD);

        EVP_PKEY_CTX_get_rsa_padding(ctx, &iPaddingMode);

        if(iPaddingMode == RSA_PKCS1_PADDING) {
            tRSAState.Data.tPKCS1V15.tKey.dwKeyNSize = BN_num_bytes(pBnN);
            tRSAState.Data.tPKCS1V15.tKey.dwKeyDSize = BN_num_bytes(pBnD);

            tRSAState.Data.tPKCS1V15.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tPKCS1V15.tKey.dwKeyNSize);
            tRSAState.Data.tPKCS1V15.tKey.pbyKeyD = (unsigned char*)calloc(1, tRSAState.Data.tPKCS1V15.tKey.dwKeyDSize);

            BN_bn2bin(pBnN, tRSAState.Data.tPKCS1V15.tKey.pbyKeyN);
            BN_bn2bin(pBnD, tRSAState.Data.tPKCS1V15.tKey.pbyKeyD);

            tRSAState.Data.tPKCS1V15.dwModulusBits = BN_num_bits(pBnN);
            tRSAState.Data.tPKCS1V15.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

            tRSAState.Data.tPKCS1V15.dwWrappedDataBytes = inlen;
            tRSAState.Data.tPKCS1V15.pbyWrappedData = sfzutf_discard_const(in);
            tRSAState.Data.tPKCS1V15.dwPlainDataBytes = *outlen;
            tRSAState.Data.tPKCS1V15.pbyPlainData = out;
        } else if (iPaddingMode == RSA_PKCS1_OAEP_PADDING) {
            tRSAState.Data.tOAEP.tKey.dwKeyNSize = BN_num_bytes(pBnN);
            tRSAState.Data.tOAEP.tKey.dwKeyDSize = BN_num_bytes(pBnD);

            tRSAState.Data.tOAEP.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tOAEP.tKey.dwKeyNSize);
            tRSAState.Data.tOAEP.tKey.pbyKeyD = (unsigned char*)calloc(1, tRSAState.Data.tOAEP.tKey.dwKeyDSize);

            BN_bn2bin(pBnN, tRSAState.Data.tOAEP.tKey.pbyKeyN);
            BN_bn2bin(pBnD, tRSAState.Data.tOAEP.tKey.pbyKeyD);

            tRSAState.Data.tOAEP.dwModulusBits = BN_num_bits(pBnN);
            tRSAState.Data.tOAEP.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

            tRSAState.Data.tOAEP.dwWrappedDataBytes = inlen;
            tRSAState.Data.tOAEP.pbyWrappedData = sfzutf_discard_const(in);
            tRSAState.Data.tOAEP.dwPlainDataBytes = *outlen;
            tRSAState.Data.tOAEP.pbyPlainData = out;
        }

        ptHandle = ptRSAInfo->ptHandle;

        if(ptHandle == NULL) {
            printf("%s(): ptHandle == NULL!\n", __func__);
            return 0;
        }

        //Can using RSA_private_decrypt to calculate the length of the plain text data,
        //But not only get the length, but also this function performs fully software decryption.
        //unsigned int length = RSA_private_decrypt(tRSAState.Data.tPKCS1V15.dwWrappedDataBytes, tRSAState.Data.tPKCS1V15.pbyWrappedData, tRSAState.Data.tPKCS1V15.pbyPlainData/* NULL*/, pRSAKey, RSA_PKCS1_PADDING);

        if( 0 != VMF_RSA_Decrypt(ptHandle, &tRSAState) ) {
            printf("%s(): VMF_RSA_Encrypt fail!\n", __func__);
            break;
        }

        ret = 1;
    } while(0);

    BN_CTX_end(pBNCtx);
    BN_CTX_free(pBNCtx);

    return ret;
}

int SecretSkin_rsa_sign(EVP_PKEY_CTX *ctx, unsigned char *sig, size_t *siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_RSA_STATE_T tRSAState;
    TRSAInfo *ptRSAInfo = NULL;
    VMF_RSA_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    RSA *pRSAKey = NULL;
    BN_CTX *pBNCtx = NULL;
    const BIGNUM *pBnN = NULL, *pBnE = NULL, *pBnD = NULL;
    int ret = 0;

    memset(&tRSAState, 0, sizeof(VMF_RSA_STATE_T));

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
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

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if(sig == NULL && siglen != NULL) {
            //TODO: remove it
            printf("EVP_PKEY_size(pKey) = %d\n", EVP_PKEY_size(pKey));
            *siglen = EVP_PKEY_size(pKey);
            return 1;
        }

        if((pRSAKey = (RSA*)EVP_PKEY_get1_RSA(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        pBNCtx = BN_CTX_new();
        BN_CTX_start(pBNCtx);
        pBnN= BN_CTX_get(pBNCtx);
        pBnE = BN_CTX_get(pBNCtx);
        pBnD = BN_CTX_get(pBNCtx);
        if (pBnN == NULL || pBnE == NULL || pBnD == NULL) {
            printf("%s(): Initialize n or e or d failed!\n", __func__);
            break;
        }

        RSA_get0_key(pRSAKey, &pBnN, &pBnE, &pBnD);

        tRSAState.Data.tPSS.tKey.dwKeyNSize = BN_num_bytes(pBnN);
        tRSAState.Data.tPSS.tKey.dwKeyDSize = BN_num_bytes(pBnD);

        tRSAState.Data.tPSS.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tPSS.tKey.dwKeyNSize);
        tRSAState.Data.tPSS.tKey.pbyKeyD = (unsigned char*)calloc(1, tRSAState.Data.tPSS.tKey.dwKeyDSize);

        BN_bn2bin(pBnN, tRSAState.Data.tPSS.tKey.pbyKeyN);
        BN_bn2bin(pBnD, tRSAState.Data.tPSS.tKey.pbyKeyD);

        tRSAState.Data.tPSS.dwModulusBits = BN_num_bits(pBnN);
        tRSAState.Data.tPSS.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

        tRSAState.Data.tPSS.dwMsgBytes = tbslen;
        tRSAState.Data.tPSS.pbyMsg = sfzutf_discard_const(tbs);
        tRSAState.Data.tPSS.dwSignatureBytes = *siglen;
        tRSAState.Data.tPSS.pbySignature = sig;

        ptHandle = ptRSAInfo->ptHandle;

        if(ptHandle == NULL) {
            printf("%s(): ptHandle == NULL!\n", __func__);
            return 0;
        }

        if( 0 != VMF_RSA_Sign(ptHandle, &tRSAState) ) {
            printf("%s(): VMF_RSA_Sign fail!\n", __func__);
            break;
        }

        ret = 1;
    } while(0);

    BN_CTX_end(pBNCtx);
    BN_CTX_free(pBNCtx);

    return ret;
}

int SecretSkin_rsa_verify(EVP_PKEY_CTX *ctx, const unsigned char *sig, size_t siglen, const unsigned char *tbs, size_t tbslen)
{
    VMF_RSA_STATE_T tRSAState;
    TRSAInfo *ptRSAInfo = NULL;
    VMF_RSA_HANDLE_T *ptHandle = NULL;
    EVP_PKEY *pKey = NULL;
    RSA *pRSAKey = NULL;
    BN_CTX *pBNCtx = NULL;
    const BIGNUM *pBnN = NULL, *pBnE = NULL, *pBnD = NULL;
    int ret = 0;

    memset(&tRSAState, 0, sizeof(VMF_RSA_STATE_T));

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
            return 0;
        }

        if((sig == NULL) ||(siglen == 0) ||
            (tbs == NULL) || (tbslen == 0)) {
            printf("%s(): Input error!\n", __func__);
            return 0;
        }

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        if ((pKey = EVP_PKEY_CTX_get0_pkey(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get0_pkey error!\n", __func__);
            return 0;
        }

        if((pRSAKey = (RSA*)EVP_PKEY_get1_RSA(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        pBNCtx = BN_CTX_new();
        BN_CTX_start(pBNCtx);
        pBnN= BN_CTX_get(pBNCtx);
        pBnE = BN_CTX_get(pBNCtx);
        pBnD = BN_CTX_get(pBNCtx);
        if (pBnN == NULL || pBnE == NULL || pBnD == NULL) {
            printf("%s(): Initialize n or e or d failed!\n", __func__);
            break;
        }

        RSA_get0_key(pRSAKey, &pBnN, &pBnE, &pBnD);

        tRSAState.Data.tPSS.tKey.dwKeyNSize = BN_num_bytes(pBnN);
        tRSAState.Data.tPSS.tKey.dwKeyESize = BN_num_bytes(pBnE);

        tRSAState.Data.tPSS.tKey.pbyKeyN = (unsigned char*)calloc(1, tRSAState.Data.tPSS.tKey.dwKeyNSize);
        tRSAState.Data.tPSS.tKey.pbyKeyE = (unsigned char*)calloc(1, tRSAState.Data.tPSS.tKey.dwKeyESize);

        BN_bn2bin(pBnN, tRSAState.Data.tPSS.tKey.pbyKeyN);
        BN_bn2bin(pBnE, tRSAState.Data.tPSS.tKey.pbyKeyE);

        tRSAState.Data.tPSS.dwModulusBits = BN_num_bits(pBnN);
        tRSAState.Data.tPSS.dwHashBits = EVP_MD_size(ptRSAInfo->tRsaPkeyCtx.md)*8;

        tRSAState.Data.tPSS.dwMsgBytes = tbslen;
        tRSAState.Data.tPSS.pbyMsg = sfzutf_discard_const(tbs);
        tRSAState.Data.tPSS.dwSignatureBytes = siglen;
        tRSAState.Data.tPSS.pbySignature = sfzutf_discard_const(sig);

        ptHandle = ptRSAInfo->ptHandle;

        if(ptHandle == NULL) {
            printf("%s(): ptHandle == NULL!\n", __func__);
            return 0;
        }

        if(VMF_RSA_Verify(ptHandle, &tRSAState) != 0) {
            if(ret == -18) {
                printf("%s(): RSA PSS verify failed\n", __func__);
            } else {
                printf("%s(): An error occured when doing RSA PSS verify.\n", __func__);
            }
            break;
        }

        ret = 1;
    } while(0);

    BN_CTX_end(pBNCtx);
    BN_CTX_free(pBNCtx);

    return ret;
}

static int check_padding_md(const EVP_MD *md, int padding)
{
    int mdnid;

    if (!md)
        return 1;

    mdnid = EVP_MD_type(md);

    if (padding == RSA_NO_PADDING) {
        printf("[%s:%s:%u] Error : padding == RSA_NO_PADDING!\n", __func__, __FILE__, __LINE__);
        return 0;
    }

    if (padding == RSA_X931_PADDING) {
        if (RSA_X931_hash_id(mdnid) == -1) {
            printf("[%s:%s:%u] Error : RSA_R_INVALID_X931_DIGEST!\n", __func__, __FILE__, __LINE__);
            return 0;
        }
    } else {
        switch(mdnid) {
        /* List of all supported RSA digests */
            case NID_sha1:
            case NID_sha224:
            case NID_sha256:
            case NID_sha384:
            case NID_sha512:
            case NID_md5:
            case NID_md5_sha1:
            case NID_md2:
            case NID_md4:
            case NID_mdc2:
            case NID_ripemd160:
            case NID_sha3_224:
            case NID_sha3_256:
            case NID_sha3_384:
            case NID_sha3_512:
            return 1;

        default:
            printf("[%s:%s:%u] Error : RSA_R_INVALID_DIGEST!\n", __func__, __FILE__, __LINE__);
            //RSAerr(RSA_F_CHECK_PADDING_MD, RSA_R_INVALID_DIGEST);
            return 0;

        }
    }

    return 1;
}

static int SecretSkin_rsa_ctrl(EVP_PKEY_CTX *ctx, int type, int p1, void *p2)
{
    TRSAInfo *ptRSAInfo = NULL;
    RSA_PKEY_CTX *rctx = NULL;

    do {
        if(ctx == NULL) {
            printf("[%s:%s:%u] EVP_PKEY == NULL!\n", __func__, __FILE__, __LINE__);
            break;
        }

        if((ptRSAInfo = (TRSAInfo*)EVP_PKEY_CTX_get_data(ctx)) == NULL) {
            printf("%s(): EVP_PKEY_CTX_get_data error!\n", __func__);
            return 0;
        }

        rctx = &ptRSAInfo->tRsaPkeyCtx;

        switch (type) {
            case EVP_PKEY_CTRL_RSA_PADDING:
                if ((p1 >= RSA_PKCS1_PADDING) && (p1 <= RSA_PKCS1_PSS_PADDING)) {
                    // must checked
                    int ppkey_id = 0, pflags = 0;
                    if (!check_padding_md(rctx->md, p1))
                        return 0;
                    if (p1 == RSA_PKCS1_PSS_PADDING) {
                        if (!(EVP_PKEY_CTX_get_operation(ctx) &
                              (EVP_PKEY_OP_SIGN | EVP_PKEY_OP_VERIFY)))
                            goto bad_pad;
                        if (!rctx->md)
                            rctx->md = EVP_sha1();
                    }/* else if (pkey_ctx_is_pss(ctx)) {
                        goto bad_pad;
                    }*/
                    EVP_PKEY_meth_get0_info(&ppkey_id, &pflags, SecretSkin_rsa_md);
                    if(ppkey_id == EVP_PKEY_RSA_PSS) {
                        goto bad_pad;
                    }
                    if (p1 == RSA_PKCS1_OAEP_PADDING) {
                        if (!(EVP_PKEY_CTX_get_operation(ctx) & EVP_PKEY_OP_TYPE_CRYPT))
                            goto bad_pad;
                        if (!rctx->md)
                            rctx->md = EVP_sha1();
                    }

                    rctx->pad_mode = p1;
                    return 1;
                }
bad_pad:
                printf("%s(): RSA_R_ILLEGAL_OR_UNSUPPORTED_PADDING_MODE!\n", __func__);
                return -2;

            case EVP_PKEY_CTRL_GET_RSA_PADDING:
                *(int *)p2 = rctx->pad_mode;
                return 1;

            case EVP_PKEY_CTRL_MD:
                if (!check_padding_md(p2, rctx->pad_mode)) {
                    printf("%s(): EVP_PKEY_CTRL_MDcheck_padding_md failed \n", __func__);
                    return 0;
                }
                // must checked , don't know what's this.
                /*
                if (rsa_pss_restricted(rctx)) {
                    if (EVP_MD_type(rctx->md) == EVP_MD_type(p2))
                        return 1;
                    RSAerr(RSA_F_PKEY_RSA_CTRL, RSA_R_DIGEST_NOT_ALLOWED);
                    return 0;
                }
                */

                rctx->md = p2;
                return 1;

            case EVP_PKEY_CTRL_GET_MD:
                *(const EVP_MD **)p2 = rctx->md;
                return 1;

            default:
                printf("%s(): Type %d is not supported in %s!\n", __func__, type, __func__);
                return -2;

        }
    } while(0);

    return 0;
}

static void SecretSkin_rsa_cleanup(EVP_PKEY_CTX *ctx)
{
    TRSAInfo *ptRSAInfo = (TRSAInfo *)EVP_PKEY_CTX_get_data(ctx);

    if(ptRSAInfo != NULL) {
        VMF_RSA_Release(ptRSAInfo->ptHandle);
        if(ptRSAInfo->tRsaPkeyCtx.tbuf)
            free(ptRSAInfo->tRsaPkeyCtx.tbuf);
        if(ptRSAInfo->tRsaPkeyCtx.oaep_label)
            free(ptRSAInfo->tRsaPkeyCtx.oaep_label);
        free(ptRSAInfo);
        EVP_PKEY_CTX_set_data(ctx, NULL);
    }
}

#if 0
int SecretSkin_rsa_init(RSA *rsa)
{
    TRSAInfo*   ptRSAInfo = (TRSAInfo *)RSA_meth_get0_app_data(RSA_PKCS1_OpenSSL());

    if(ptRSAInfo == NULL) {
        ptRSAInfo = (TRSAInfo *)calloc(sizeof(TRSAInfo), 1);
        RSA_meth_set0_app_data(sfzutf_discard_const(RSA_PKCS1_OpenSSL()), ptRSAInfo);
    }

    ptRSAInfo->ptHandle = VMF_RSA_Init();

    return RSA_meth_get_init(RSA_PKCS1_OpenSSL())(rsa);
}

int SecretSkin_rsa_finish(RSA *rsa)
{
    TRSAInfo*   ptRSAInfo = (TRSAInfo *)RSA_meth_get0_app_data(RSA_PKCS1_OpenSSL());
    if(ptRSAInfo != NULL) {
        VMF_RSA_Release(ptRSAInfo->ptHandle);
        free(ptRSAInfo);
        RSA_meth_set0_app_data(sfzutf_discard_const(RSA_PKCS1_OpenSSL()), NULL);
    }
    return RSA_meth_get_finish(RSA_PKCS1_OpenSSL())(rsa);
}
#endif
EVP_PKEY_METHOD* SecretSkin_load_rsa_md()
{
    if(SecretSkin_rsa_md == NULL) {
        SecretSkin_rsa_md = EVP_PKEY_meth_new(EVP_PKEY_RSA, 0);
    }
    return Loading_SecretSkin_rsa_md();
}

void SecretSkin_free_rsa_md()
{
    EVP_PKEY_meth_free(SecretSkin_rsa_md);
}

EVP_PKEY_METHOD* Loading_SecretSkin_rsa_md()
{
    EVP_PKEY_meth_set_init(SecretSkin_rsa_md, SecretSkin_rsa_init);
    EVP_PKEY_meth_set_sign(SecretSkin_rsa_md, NULL, SecretSkin_rsa_sign);
    EVP_PKEY_meth_set_verify(SecretSkin_rsa_md, NULL, SecretSkin_rsa_verify);
    EVP_PKEY_meth_set_encrypt(SecretSkin_rsa_md, NULL, SecretSkin_rsa_encrypt);
    EVP_PKEY_meth_set_decrypt(SecretSkin_rsa_md, NULL, SecretSkin_rsa_decrypt);
    EVP_PKEY_meth_set_ctrl(SecretSkin_rsa_md, SecretSkin_rsa_ctrl, NULL);
    EVP_PKEY_meth_set_cleanup(SecretSkin_rsa_md, SecretSkin_rsa_cleanup);

    return SecretSkin_rsa_md;
}

