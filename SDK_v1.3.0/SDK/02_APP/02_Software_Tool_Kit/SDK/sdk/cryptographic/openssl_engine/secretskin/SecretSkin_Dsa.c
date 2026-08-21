#include <string.h>
#include "SecretSkin_Dsa.h"

DSA_METHOD *SecretSkin_dsa_md = NULL;

#ifndef OPENSSL_NO_DSA
int SecretSkin_dsa_init(DSA *dsa)
{
    TDSAInfo*   ptDSAInfo = (TDSAInfo *)DSA_meth_get0_app_data(DSA_get_method(dsa));

    if(ptDSAInfo == NULL) {
        ptDSAInfo = (TDSAInfo *)calloc(sizeof(TDSAInfo), 1);
        DSA_meth_set0_app_data(sfzutf_discard_const(DSA_get_method(dsa)), ptDSAInfo);
    }

    ptDSAInfo->ptHandle = VMF_DSA_Init();

    DSA_set_flags(dsa, DSA_FLAG_CACHE_MONT_P);

    return 1;
}

DSA_SIG* SecretSkin_dsa_do_sign(const unsigned char *dgst, int dlen, DSA *dsa)
{
    TDSAInfo*   ptDSAInfo = NULL;
    VMF_DSA_HANDLE_T* ptHandle = NULL;
    VMF_DSA_STATE_T tDSAState;
    unsigned char* dsa_p = NULL;
    DSA_SIG *pDsaSig = NULL;
    int ok = 0;

    memset(&tDSAState, 0, sizeof(VMF_DSA_STATE_T));

    do {
        ptDSAInfo = (TDSAInfo *)DSA_meth_get0_app_data(DSA_get_method(dsa));
        if ( unlikely ( (NULL == ptDSAInfo) ||
                         (NULL == (ptHandle = ptDSAInfo->ptHandle)) ) ) {
            printf("%s(): Invalid inputs!\n", __func__);
            break;
        }

        if ( unlikely( (pDsaSig = DSA_SIG_new()) == NULL ) ) {
            printf("%s(): DSA_SIG_new fail!\n", __func__);
            break;
        }

        tDSAState.pbyPrivateData = (unsigned char*)calloc(1, BN_num_bytes(DSA_get0_priv_key(dsa)));
        dsa_p = (unsigned char*)calloc(1, BN_num_bytes(DSA_get0_p(dsa)));
        if ( unlikely( (NULL == tDSAState.pbyPrivateData) || (NULL == dsa_p) ) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(DSA_get0_priv_key(dsa), tDSAState.pbyPrivateData);
        tDSAState.dwNBits = BN_bn2bin(DSA_get0_p(dsa), dsa_p) * 8;
        tDSAState.pbyMessageData = sfzutf_discard_const(dgst);
        tDSAState.dwMessageSize = (unsigned int)dlen;

        if(0 != VMF_DSA_Do_Sign(ptHandle, &tDSAState)) {
            printf("VMF_DSA_Do_Sign failed!\n");
            break;
        }

        ok = DSA_SIG_set0(pDsaSig,
                     BN_bin2bn(tDSAState.pbySignatureR, tDSAState.dwSignatureRSize, NULL),
                     BN_bin2bn(tDSAState.pbySignatureS, tDSAState.dwSignatureSSize, NULL));
        if ( unlikely (0 == ok) ) {
            printf("%s(): DSA_SIG_set0 fail!\n", __func__);
            free(tDSAState.pbySignatureR);
            free(tDSAState.pbySignatureS);
            free(pDsaSig);
            pDsaSig = NULL;
        }
    }while (0);

    free(tDSAState.pbyPrivateData);
    free(dsa_p);

    return pDsaSig;
}

int SecretSkin_dsa_do_verify(const unsigned char *dgst, int dgst_len, DSA_SIG *sig, DSA *dsa)
{
    TDSAInfo*   ptDSAInfo = NULL;
    VMF_DSA_HANDLE_T* ptHandle = NULL;
    VMF_DSA_STATE_T tDSAState;
    unsigned char* dsa_q = NULL;
    const BIGNUM *pr = NULL, *ps = NULL;
    int ok = 0;

    memset(&tDSAState, 0, sizeof(tDSAState));

    do {
        ptDSAInfo = (TDSAInfo *)DSA_meth_get0_app_data(DSA_get_method(dsa));
        if ( unlikely ( (NULL == dgst) || (0 == dgst_len) ||
                         (NULL == sig) ||
                         (NULL == ptDSAInfo) ||
                         (NULL == (ptHandle = ptDSAInfo->ptHandle)) ) ) {
            printf("%s(): Invalid inputs!\n", __func__);
            break;
        }

        DSA_SIG_get0(sig, &pr, &ps);
        tDSAState.pbySignatureR = (unsigned char*)calloc(1, BN_num_bytes(pr));
        tDSAState.pbySignatureS = (unsigned char*)calloc(1, BN_num_bytes(ps));
        tDSAState.pbyPublicData = (unsigned char*)calloc(1, BN_num_bytes(DSA_get0_pub_key(dsa)));
        if ( unlikely ( (NULL == tDSAState.pbySignatureR) || 
                         (NULL == tDSAState.pbySignatureS) ||
                         (NULL == tDSAState.pbyPublicData) ) ) {
            printf("%s(): Out of memory!\n", __func__);
            break;
        }
        BN_bn2bin(DSA_get0_pub_key(dsa), tDSAState.pbyPublicData);
        tDSAState.dwNBits = BN_bn2bin(DSA_get0_q(dsa), dsa_q) * 8;
        tDSAState.pbyMessageData = sfzutf_discard_const(dgst);
        tDSAState.dwMessageSize = (unsigned int)dgst_len;
        tDSAState.dwSignatureRSize = BN_bn2bin(pr, tDSAState.pbySignatureR);
        tDSAState.dwSignatureSSize = BN_bn2bin(ps, tDSAState.pbySignatureS);

        if(0 != VMF_DSA_Do_Verify(ptHandle, &tDSAState)) {
            printf("%s(): VMF_DSA_Do_Verify failed!\n", __func__);
            break;
        }

        ok = 1;
    }while (0);

    free(tDSAState.pbyPublicData);
    free(tDSAState.pbySignatureR);
    free(tDSAState.pbySignatureS);

    return ok;
}

int SecretSkin_dsa_keygen(DSA *dsa)
{
    int ok = 0;
    BN_CTX *ctx = NULL;
    BIGNUM *pub_key = NULL, *priv_key = NULL;

    if ((ctx = BN_CTX_new()) == NULL)
        goto err;

    if (DSA_get0_priv_key(dsa) == NULL) {
        if ((priv_key = BN_secure_new()) == NULL)
            goto err;
    } else
        priv_key = sfzutf_discard_const(DSA_get0_priv_key(dsa));

    do
        if (!BN_priv_rand_range(priv_key, DSA_get0_q(dsa)))
            goto err;
    while (BN_is_zero(priv_key));

    if (DSA_get0_pub_key(dsa) == NULL) {
        if ((pub_key = BN_new()) == NULL)
            goto err;
    } else
        pub_key = sfzutf_discard_const(DSA_get0_pub_key(dsa));

    {
        BIGNUM *prk = BN_new();

        if (prk == NULL)
            goto err;
        BN_with_flags(prk, priv_key, BN_FLG_CONSTTIME);

        if (!BN_mod_exp(pub_key, DSA_get0_g(dsa), prk, DSA_get0_p(dsa), ctx)) {
            BN_free(prk);
            goto err;
        }
        /* We MUST free prk before any further use of priv_key */
        BN_free(prk);
    }

    DSA_set0_key(dsa, pub_key, priv_key);

    ok = 1;

err:
    if (pub_key != DSA_get0_pub_key(dsa))
        BN_free(pub_key);
    if (priv_key != DSA_get0_priv_key(dsa))
        BN_free(priv_key);
    BN_CTX_free(ctx);
    return ok;
}

int SecretSkin_dsa_paramgen(DSA *dsa, int bits, const unsigned char *seed_in, int seed_len,
                            int *counter_ret, unsigned long *h_ret, BN_GENCB *cb)
{
    const EVP_MD *evpmd = bits >= 2048 ? EVP_sha256() : EVP_sha1();
    size_t qbits = EVP_MD_size(evpmd) * 8;

    int ok = 0;
    unsigned char seed[SHA256_DIGEST_LENGTH] = {0};
    unsigned char md[SHA256_DIGEST_LENGTH] = {0};
    unsigned char buf[SHA256_DIGEST_LENGTH] = {0}, buf2[SHA256_DIGEST_LENGTH] = {0};
    BIGNUM *r0, *W, *X, *c, *test;
    BIGNUM *g = NULL, *q = NULL, *p = NULL;
    BN_MONT_CTX *mont = NULL;
    int i, k, n = 0, m = 0, qsize = qbits >> 3;
    int counter = 0;
    int r = 0;
    BN_CTX *ctx = NULL;
    unsigned int h = 2;

    if (qsize != SHA_DIGEST_LENGTH && qsize != SHA224_DIGEST_LENGTH &&
        qsize != SHA256_DIGEST_LENGTH)
        /* invalid q size */
        return 0;

    if (evpmd == NULL) {
        if (qsize == SHA_DIGEST_LENGTH)
            evpmd = EVP_sha1();
        else if (qsize == SHA224_DIGEST_LENGTH)
            evpmd = EVP_sha224();
        else
            evpmd = EVP_sha256();
    } else {
        qsize = EVP_MD_size(evpmd);
    }

    if (bits < 512)
        bits = 512;

    bits = (bits + 63) / 64 * 64;

    if (seed_in != NULL) {
        if (seed_len < qsize) {
            DSAerr(DSA_F_DSA_BUILTIN_PARAMGEN, DSA_R_SEED_LEN_SMALL);
            return 0;
        }
        if (seed_len > qsize) {
            /* Only consume as much seed as is expected. */
            seed_len = qsize;
        }
        memcpy(seed, seed_in, seed_len);
    }

    if ((mont = BN_MONT_CTX_new()) == NULL)
        goto err;

    if ((ctx = BN_CTX_new()) == NULL)
        goto err;

    BN_CTX_start(ctx);

    r0 = BN_CTX_get(ctx);
    g = BN_CTX_get(ctx);
    W = BN_CTX_get(ctx);
    q = BN_CTX_get(ctx);
    X = BN_CTX_get(ctx);
    c = BN_CTX_get(ctx);
    p = BN_CTX_get(ctx);
    test = BN_CTX_get(ctx);

    if (test == NULL)
        goto err;

    if (!BN_lshift(test, BN_value_one(), bits - 1))
        goto err;

    for (;;) {
        for (;;) {              /* find q */
            int use_random_seed = (seed_in == NULL);

            /* step 1 */
            if (!BN_GENCB_call(cb, 0, m++))
                goto err;

            if (use_random_seed) {
                if (RAND_bytes(seed, qsize) <= 0)
                    goto err;
            } else {
                /* If we come back through, use random seed next time. */
                seed_in = NULL;
            }
            memcpy(buf, seed, qsize);
            memcpy(buf2, seed, qsize);
            /* precompute "SEED + 1" for step 7: */
            for (i = qsize - 1; i >= 0; i--) {
                buf[i]++;
                if (buf[i] != 0)
                    break;
            }

            /* step 2 */
            if (!EVP_Digest(seed, qsize, md, NULL, evpmd, NULL))
                goto err;
            if (!EVP_Digest(buf, qsize, buf2, NULL, evpmd, NULL))
                goto err;
            for (i = 0; i < qsize; i++)
                md[i] ^= buf2[i];

            /* step 3 */
            md[0] |= 0x80;
            md[qsize - 1] |= 0x01;
            if (!BN_bin2bn(md, qsize, q))
                goto err;

            /* step 4 */
            r = BN_is_prime_fasttest_ex(q, DSS_prime_checks, ctx, use_random_seed, cb);
            if (r > 0)
                break;
            if (r != 0)
                goto err;

            /* do a callback call */
            /* step 5 */
        }

        if (!BN_GENCB_call(cb, 2, 0))
            goto err;
        if (!BN_GENCB_call(cb, 3, 0))
            goto err;

        /* step 6 */
        counter = 0;
        /* "offset = 2" */

        n = (bits - 1) / 160;

        for (;;) {
            if ((counter != 0) && !BN_GENCB_call(cb, 0, counter))
                goto err;

            /* step 7 */
            BN_zero(W);
            /* now 'buf' contains "SEED + offset - 1" */
            for (k = 0; k <= n; k++) {
                /*
                 * obtain "SEED + offset + k" by incrementing:
                 */
                for (i = qsize - 1; i >= 0; i--) {
                    buf[i]++;
                    if (buf[i] != 0)
                        break;
                }

                if (!EVP_Digest(buf, qsize, md, NULL, evpmd, NULL))
                    goto err;

                /* step 8 */
                if (!BN_bin2bn(md, qsize, r0))
                    goto err;
                if (!BN_lshift(r0, r0, (qsize << 3) * k))
                    goto err;
                if (!BN_add(W, W, r0))
                    goto err;
            }

            /* more of step 8 */
            if (!BN_mask_bits(W, bits - 1))
                goto err;
            if (!BN_copy(X, W))
                goto err;
            if (!BN_add(X, X, test))
                goto err;

            /* step 9 */
            if (!BN_lshift1(r0, q))
                goto err;
            if (!BN_mod(c, X, r0, ctx))
                goto err;
            if (!BN_sub(r0, c, BN_value_one()))
                goto err;
            if (!BN_sub(p, X, r0))
                goto err;

            /* step 10 */
            if (BN_cmp(p, test) >= 0) {
                /* step 11 */
                r = BN_is_prime_fasttest_ex(p, DSS_prime_checks, ctx, 1, cb);
                if (r > 0)
                    goto end;   /* found it */
                if (r != 0)
                    goto err;
            }

            /* step 13 */
            counter++;
            /* "offset = offset + n + 1" */

            /* step 14 */
            if (counter >= 4096)
                break;
        }
    }

end:
    if (!BN_GENCB_call(cb, 2, 1))
        goto err;

    /* We now need to generate g */
    /* Set r0=(p-1)/q */
    if (!BN_sub(test, p, BN_value_one()))
        goto err;
    if (!BN_div(r0, NULL, test, q, ctx))
        goto err;

    if (!BN_set_word(test, h))
        goto err;
    if (!BN_MONT_CTX_set(mont, p, ctx))
        goto err;

    for (;;) {
        /* g=test^r0%p */
        if (!BN_mod_exp_mont(g, test, r0, p, ctx, mont))
            goto err;
        if (!BN_is_one(g))
            break;
        if (!BN_add(test, test, BN_value_one()))
            goto err;
        h++;
    }

    if (!BN_GENCB_call(cb, 3, 1))
        goto err;

    ok = 1;
err:
    if (ok) {
        //BN_free(dsa->p);
        //BN_free(dsa->q);
        //BN_free(dsa->g);
        //dsa->p = BN_dup(p);
        //dsa->q = BN_dup(q);
        //dsa->g = BN_dup(g);
        DSA_set0_pqg(dsa,  BN_dup(p), BN_dup(q), BN_dup(g));

        if (DSA_get0_p(dsa) == NULL || DSA_get0_q(dsa) == NULL || DSA_get0_g(dsa) == NULL) {
            ok = 0;
            goto err;
        }
        if (counter_ret != NULL)
            *counter_ret = counter;
        if (h_ret != NULL)
            *h_ret = h;
    }
    BN_CTX_end(ctx);
    BN_CTX_free(ctx);
    BN_MONT_CTX_free(mont);
    return ok;
}

int SecretSkin_dsa_finish(DSA *dsa)
{
    TDSAInfo*   ptDSAInfo = (TDSAInfo *)DSA_meth_get0_app_data(DSA_get_method(dsa));
    if(ptDSAInfo != NULL) {
        VMF_DSA_Release(ptDSAInfo->ptHandle);
        free(ptDSAInfo);
        DSA_meth_set0_app_data(sfzutf_discard_const(DSA_get_method(dsa)), NULL);
    }
    return 1;
}

DSA_METHOD* SecretSkin_load_dsa_md()
{
    if(SecretSkin_dsa_md == NULL) {
        SecretSkin_dsa_md = sfzutf_discard_const(DSA_OpenSSL());
    }
    return Loading_SecretSkin_dsa_md();
}

void SecretSkin_free_dsa_md()
{
    DSA_meth_free(SecretSkin_dsa_md);
}

DSA_METHOD* Loading_SecretSkin_dsa_md()
{
    if(((SecretSkin_dsa_md = DSA_meth_new("OpenSSL DSA method", DSA_FLAG_FIPS_METHOD)) == NULL
        || !DSA_meth_set_sign(SecretSkin_dsa_md, SecretSkin_dsa_do_sign)
        || !DSA_meth_set_verify(SecretSkin_dsa_md, SecretSkin_dsa_do_verify)
        || !DSA_meth_set_init(SecretSkin_dsa_md, SecretSkin_dsa_init)
        || !DSA_meth_set_finish(SecretSkin_dsa_md, SecretSkin_dsa_finish)
        || !DSA_meth_set_paramgen(SecretSkin_dsa_md, SecretSkin_dsa_paramgen)
        || !DSA_meth_set_keygen(SecretSkin_dsa_md, SecretSkin_dsa_keygen))) {
        printf("Loading_SecretSkin_dsa_md failed\n");
        DSA_meth_free(SecretSkin_dsa_md);
        SecretSkin_dsa_md = NULL;
    } else {
        return SecretSkin_dsa_md;
    }
    return SecretSkin_dsa_md;
}
#endif
