#ifndef __SECRET_SKIN_H__
#define __SECRET_SKIN_H__

#include <openssl/crypto.h>
#include <openssl/engine.h>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <data_crypto_eip130.h>
#include <sys/time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SECRETSKIN_VERSION      MAKEFOURCC(1, 0, 0, 16)
//#define TIME_PROFILE

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef void (*block128_f) (const unsigned char in[16], unsigned char out[16], const void *key);
typedef void (*ctr128_f) (const unsigned char *in, unsigned char *out, size_t blocks, const void *key, const unsigned char ivec[16]);

/***********************  GCM declaration ***********************/

/*- GCM definitions */ typedef struct {
    unsigned long long hi, lo;
} u128;

struct gcm128_context {
    /* Following 6 names follow names in GCM specification */
    union {
        unsigned long long u[2];
        unsigned int d[4];
        unsigned char c[16];
        size_t t[16 / sizeof(size_t)];
    } Yi, EKi, EK0, len, Xi, H;
    /*
     * Relative position of Xi, H and pre-computed Htable is used in some
     * assembler modules, i.e. don't change the order!
     */
#if TABLE_BITS==8
    u128 Htable[256];
#else
    u128 Htable[16];
    void (*gmult) (unsigned long long Xi[2], const u128 Htable[16]);
    void (*ghash) (unsigned long long Xi[2], const u128 Htable[16], const unsigned char *inp, size_t len);
#endif
    unsigned int mres, ares;
    block128_f block;
    void *key;
#if !defined(OPENSSL_SMALL_FOOTPRINT)
    unsigned char Xn[48];
#endif
};

typedef struct gcm128_context GCM128_CONTEXT;

typedef struct {
    union {
        double align;
        AES_KEY ks;
    } ks;                       /* AES key schedule to use */
    int key_set;                /* Set if key initialised */
    int iv_set;                 /* Set if an iv is set */
    GCM128_CONTEXT gcm;
    unsigned char *iv;          /* Temporary IV store */
    int ivlen;                  /* IV length */
    unsigned char tag[16];
    int len_set;                /* Set if message length set */
    int taglen;
    int iv_gen;                 /* It is OK to generate IVs */
    int tls_aad_len;            /* TLS AAD length */
    unsigned char* pbyAadData;
    int aad_len;
    ctr128_f ctr;
} EVP_GCM_CTX;

/********************* End GCM declaration **********************/

/***********************  CCM declaration ***********************/
typedef void (*ccm128_f) (const unsigned char *in, unsigned char *out,
                          size_t blocks, const void *key,
                          const unsigned char ivec[16],
                          unsigned char cmac[16]);

typedef struct ccm128_context {
    union {
        u64 u[2];
        u8 c[16];
    } nonce, cmac;
    u64 blocks;
    block128_f block;
    void *key;
} CCM128_CONTEXT;

typedef struct {
    union {
        double align;
        AES_KEY ks;
    } ks;                       /* AES key schedule to use */
    int key_set;                /* Set if key initialised */
    int iv_set;                 /* Set if an iv is set */
    int tag_set;                /* Set if tag is valid */
    int len_set;                /* Set if message length set */
    int L, M;                   /* L and M parameters from RFC3610 */
    int tls_aad_len;            /* TLS AAD length */
    unsigned char* pbyAadData;
    int aad_len;
    CCM128_CONTEXT ccm;
    ccm128_f str;
} EVP_CCM_CTX;

/**********************  End CCM declaration **********************/

/***********************  CHACHA declaration ***********************/
#define CHACHA_KEY_SIZE     32
#define CHACHA_CTR_SIZE     16
#define POLY1305_BLOCK_SIZE 16

typedef struct {
    union {
        double align;   /* this ensures even sizeof(EVP_CHACHA_KEY)%8==0 */
        unsigned int d[CHACHA_KEY_SIZE / 4];
    } key;
    unsigned int  counter[CHACHA_CTR_SIZE / 4];
    unsigned int  partial_len;
    //VMF_DCE_HANDLE_T*     ptDCEHandle;
} EVP_CHACHA_KEY;

typedef struct {
    EVP_CHACHA_KEY key;
    unsigned int nonce[12/4];
    unsigned char tag[POLY1305_BLOCK_SIZE];
    unsigned char tls_aad[POLY1305_BLOCK_SIZE];
    unsigned char* pbyAadData;
    struct {
        uint64_t aad, text;
    } len;
    int aad, mac_inited, tag_len, nonce_len;
    size_t tls_payload_length;
} EVP_CHACHA_AEAD_CTX;

/**********************  End CHACHA declaration **********************/

/***********************  DH declaration ***********************/
struct dh_st {
    /*
     * This first argument is used to pick up errors when a DH is passed
     * instead of a EVP_PKEY
     */
    int pad;
    int version;
    BIGNUM *p;
    BIGNUM *g;
    int32_t length;             /* optional */
    BIGNUM *pub_key;            /* g^x % p */
    BIGNUM *priv_key;           /* x */
    int flags;
    BN_MONT_CTX *method_mont_p;
    /* Place holders if we want to do X9.42 DH */
    BIGNUM *q;
    BIGNUM *j;
    unsigned char *seed;
    int seedlen;
    BIGNUM *counter;
    int references;
    CRYPTO_EX_DATA ex_data;
    const DH_METHOD *meth;
    ENGINE *engine;
    void *lock;
};

typedef struct {
    VMF_DH_HANDLE_T* ptHandle;
    VMF_DH_STATE_T  tDHState;
} TDHInfo;

/***********************  End DH declaration ***********************/

#if 0
/***********************  DSA declaration ***********************/
typedef struct {
    VMF_DSA_HANDLE_T* ptHandle;
} TDSAInfo;
/***********************  End DSA declaration ***********************/
#endif

/***********************  EC  declaration *************************/
typedef struct {
    VMF_EC_HANDLE_T* ptHandle;
    VMF_EC_STATE_T  tECState;
} TECInfo;
/*********************** End EC declaration ***********************/

/***********************  EDDSA  declaration *************************/
typedef struct {
    VMF_EDDSA_HANDLE_T* ptHandle;
    VMF_EDDSA_STATE_T tEDDSAState;
} TEDDSAInfo;
/*********************** End EDDSA declaration ***********************/

/***********************  SM2  declaration *************************/
typedef struct {
    VMF_EC_HANDLE_T* ptHandle;
    VMF_SM2_STATE_T tSM2State;
} TSM2Info;
/*********************** End SM2 declaration ***********************/

#if 0
/***********************  RSA declaration ***********************/
typedef struct {
    /* Key gen parameters */
    int nbits;
    BIGNUM *pub_exp;
    int primes;
    /* Keygen callback info */
    int gentmp[2];
    /* RSA padding mode */
    int pad_mode;
    /* message digest */
    const EVP_MD *md;
    /* message digest for MGF1 */
    const EVP_MD *mgf1md;
    /* PSS salt length */
    int saltlen;
    /* Minimum salt length or -1 if no PSS parameter restriction */
    int min_saltlen;
    /* Temp buffer */
    unsigned char *tbuf;
    /* OAEP label */
    unsigned char *oaep_label;
    size_t oaep_labellen;
} RSA_PKEY_CTX;

typedef struct {
    VMF_RSA_HANDLE_T    *ptHandle;
    RSA_PKEY_CTX        tRsaPkeyCtx;
} TRSAInfo;
/***********************  End RSA declaration ***********************/
#endif

typedef struct cipher_information {
    VMF_DCE_HANDLE_T* ptHandle;
    union {
        EVP_CCM_CTX tCCM;
        EVP_GCM_CTX tGCM;
        EVP_CHACHA_AEAD_CTX tCHACHA;
    } Context;
#ifdef TIME_PROFILE
    struct timeval tGetStartTime, tGetStopTime;
#endif
} TCipherInfo;


#define SS_HASH_MAX_BLOCK_SIZE  128 //sha512
#define SS_HASH_MAX_DIGEST_SIZE 64  //sha512

typedef struct hash_information {
    VMF_DCE_HANDLE_T* ptHandle;
    VMF_DCE_ENCRYPT_ALGO eAlgorithm;
    unsigned char   abyBuff[SS_HASH_MAX_BLOCK_SIZE];
    unsigned char   abyResults[SS_HASH_MAX_DIGEST_SIZE];
    unsigned int    dwBuffUsedLen;
    unsigned int    dwHasHashedLen;
} THashInfo;


#if 0
typedef struct cipher_information {
    unsigned char       abyKey[SS_MAX_KEY_SIZE];
    unsigned char       abyKeySch[SS_KEY_SCHEDULE_MAX_SIZE];
    VMF_DCE_STATE_T     tDCEState;
    VMF_DCE_CIPHER_T    tDCECipher;
} TCipherInfo;

typedef void (*block128_f) (const unsigned char in[16], unsigned char out[16], const void *key);
typedef void (*ctr128_f) (const unsigned char *in, unsigned char *out, size_t blocks, const void *key, const unsigned char ivec[16]);
#endif

#if 0

/*********************** CHACHA Poly1305 declaration **********************/

#define NO_TLS_PAYLOAD_LENGTH ((size_t)-1)
#define CHACHA20_POLY1305_MAX_IVLEN     12
#define CHACHA_U8TOU32(p)  ( \
                ((unsigned int)(p)[0])     | ((unsigned int)(p)[1]<<8) | \
                ((unsigned int)(p)[2]<<16) | ((unsigned int)(p)[3]<<24)  )

typedef struct {
    union {
        double align;   /* this ensures even sizeof(EVP_CHACHA_KEY)%8==0 */
        unsigned int d[CHACHA_KEY_SIZE / 4];
    } key;
    unsigned int  counter[CHACHA_CTR_SIZE / 4];
    unsigned char buf[CHACHA_BLK_SIZE];
    unsigned int  partial_len;
} EVP_CHACHA_KEY;

typedef struct {
    EVP_CHACHA_KEY key;
    unsigned int nonce[12/4];
    unsigned char tag[POLY1305_BLOCK_SIZE];
    unsigned char tls_aad[POLY1305_BLOCK_SIZE];
    struct {
        uint64_t aad, text;
    } len;
    int aad, mac_inited, tag_len, nonce_len;
    size_t tls_payload_length;
} EVP_CHACHA_AEAD_CTX;

typedef void (*poly1305_blocks_f) (void *ctx, const unsigned char *inp,
                                   size_t len, unsigned int padbit);
typedef void (*poly1305_emit_f) (void *ctx, unsigned char mac[16],
                                 const unsigned int nonce[4]);

struct poly1305_context {
    double opaque[24];  /* large enough to hold internal state, declared
                         * 'double' to ensure at least 64-bit invariant
                         * alignment across all platforms and
                         * configurations */
    unsigned int nonce[4];
    unsigned char data[POLY1305_BLOCK_SIZE];
    size_t num;
    struct {
        poly1305_blocks_f blocks;
        poly1305_emit_f emit;
    } func;
};

/***********************  GCM declaration *************************/
/*- GCM definitions */ typedef struct {
    unsigned long long hi, lo;
} u128;
/*
 * Even though permitted values for TABLE_BITS are 8, 4 and 1, it should
 * never be set to 8 [or 1]. For further information see gcm128.c.
 */
#define TABLE_BITS 4

struct gcm128_context {
    /* Following 6 names follow names in GCM specification */
    union {
        unsigned long long u[2];
        unsigned int d[4];
        unsigned char c[16];
        size_t t[16 / sizeof(size_t)];
    } Yi, EKi, EK0, len, Xi, H;
    /*
     * Relative position of Xi, H and pre-computed Htable is used in some
     * assembler modules, i.e. don't change the order!
     */
#if TABLE_BITS==8
    u128 Htable[256];
#else
    u128 Htable[16];
    void (*gmult) (unsigned long long Xi[2], const u128 Htable[16]);
    void (*ghash) (unsigned long long Xi[2], const u128 Htable[16], const unsigned char *inp, size_t len);
#endif
    unsigned int mres, ares;
    block128_f block;
    void *key;
#if !defined(OPENSSL_SMALL_FOOTPRINT)
    unsigned char Xn[48];
#endif
};

typedef struct gcm128_context GCM128_CONTEXT;

typedef struct {
    union {
        double align;
        AES_KEY ks;
    } ks;                       /* AES key schedule to use */
    unsigned char       abyKey[SS_MAX_KEY_SIZE];
    VMF_DCE_STATE_T     tDCEState;
    VMF_DCE_CIPHER_T    tDCECipher;
    unsigned int    dwRounds;
    unsigned char   ivCtr[4];
    int key_set;                /* Set if key initialised */
    int iv_set;                 /* Set if an iv is set */
    GCM128_CONTEXT gcm;
    unsigned char *iv;          /* Temporary IV store */
    int ivlen;                  /* IV length */
    int taglen;
    int iv_gen;                 /* It is OK to generate IVs */
    int tls_aad_len;            /* TLS AAD length */
    ctr128_f ctr;
} EVP_AES_GCM_CTX;
/********************* End GCM declaration **********************/

/***********************  CCM declaration ***********************/
struct ccm128_context {
    union {
        unsigned long long u[2];
        unsigned char c[16];
    } nonce, cmac;
    unsigned long long blocks;
    block128_f block;
    void *key;
};

typedef struct ccm128_context CCM128_CONTEXT;

typedef struct {
    union {
        double align;
        AES_KEY ks;
    } ks;                       /* AES key schedule to use */
    unsigned char       abyKey[SS_MAX_KEY_SIZE];
    VMF_DCE_STATE_T     tDCEState;  /* Set hardware CTR state in hardware mode */
    VMF_DCE_CIPHER_T    tDCECipher; /* Set hardware CTR cipher handler in hardware mode */
    VMF_DCE_STATE_T     tDCEState2; /* Set hardware CBC state in hardware mode */
    VMF_DCE_CIPHER_T    tDCECipher2;    /* Set hardware CBC cipher handler in hardware mode */
    int key_set;                /* Set if key initialised */
    int iv_set;                 /* Set if an iv is set */
    int tag_set;                /* Set if tag is valid */
    int len_set;                /* Set if message length set */
    int L, M;                   /* L and M parameters from RFC3610 */
    int tls_aad_len;            /* TLS AAD length */
    CCM128_CONTEXT ccm;
//    ccm128_f str;
} EVP_AES_CCM_CTX;
/**********************  End CCM declaration **********************/

#define SS_HASH_MAX_BLOCK_SIZE  128 //sha512
#define SS_HASH_MAX_DIGEST_SIZE 64  //sha512

typedef struct hash_information {
    unsigned char       abyBuff[SS_HASH_MAX_BLOCK_SIZE];
    unsigned char       abyResults[SS_HASH_MAX_DIGEST_SIZE];
    unsigned int        dwBuffUsedLen;
    unsigned int        dwHasHashedLen;
    VMF_DCE_STATE_T     tDCEState;
    VMF_DCE_HASH_T      tDCEHash;
} THashInfo;

#ifdef _REENTRANT
#include <pthread.h>
#endif // _REENTRANT_

// Global Variables - all declared in eng_SecretSkin.c
extern TSSHwRSrc        *g_ptHwRsrc;
extern void*            g_phCiphInfoPool;
extern void*            g_phHashInfoPool;
extern unsigned int     g_dwDesHwThreshold;
extern unsigned int     g_dw3DesHwThreshold;
#ifdef _DCE_AES_
extern unsigned int     g_dwAesHwThreshold;
#endif // _DCE_AES_
extern unsigned int     g_dwSha1HwThreshold;
#ifdef _DCE_SHA256_
extern unsigned int     g_dwSha256HwThreshold;
#endif // _DCE_SHA256_
#ifdef _DCE_SHA512_
extern unsigned int     g_dwSha512HwThreshold;
#endif // _DCE_SHA512_

#endif

#ifdef __cplusplus
}
#endif

#endif // __SECRET_SKIN_H__
