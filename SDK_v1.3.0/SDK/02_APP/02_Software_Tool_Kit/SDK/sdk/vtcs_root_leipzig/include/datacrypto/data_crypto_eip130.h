/*
 *******************************************************************************
 *  Copyright (c) 2010-2015 VATICS Inc. All rights reserved.
 *
 *  +-----------------------------------------------------------------+
 *  | THIS SOFTWARE IS FURNISHED UNDER A LICENSE AND MAY ONLY BE USED |
 *  | AND COPIED IN ACCORDANCE WITH THE TERMS AND CONDITIONS OF SUCH  |
 *  | A LICENSE AND WITH THE INCLUSION OF THE THIS COPY RIGHT NOTICE. |
 *  | THIS SOFTWARE OR ANY OTHER COPIES OF THIS SOFTWARE MAY NOT BE   |
 *  | PROVIDED OR OTHERWISE MADE AVAILABLE TO ANY OTHER PERSON. THE   |
 *  | OWNERSHIP AND TITLE OF THIS SOFTWARE IS NOT TRANSFERRED.        |
 *  |                                                                 |
 *  | THE INFORMATION IN THIS SOFTWARE IS SUBJECT TO CHANGE WITHOUT   |
 *  | ANY PRIOR NOTICE AND SHOULD NOT BE CONSTRUED AS A COMMITMENT BY |
 *  | VATICS INC.                                                     |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */

#ifndef DATA_CRYPTO_EIP130
#define DATA_CRYPTO_EIP130

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define likely(x)           __builtin_expect(!!(x), 1)
#define unlikely(x)         __builtin_expect(!!(x), 0)
#define Bits2Bytes(x)       ( ((x) + 7) >> 3 )
#define VMF_SYM_ALGO_MAX_KEY_SIZE   (256/8)
#define VMF_SYM_ALGO_MAX_IV_SIZE    (128/8)
#define VMF_MAX_PROCESS_DATA_SIZE   (2*1024*1024 - 1024)
#define VAL_TEST_MAX_BUFLEN         512 /** Maximum general buffer length. */
#define VMF_EVP_MAX_BLOCK_LENGTH         64
#define VMF_EVP_CRYPTO_BATCH_SIZE         4096

#define GCM_NO_RANDOM_IV      // Turn on/off this define as the same name as the one in openssl_cipher.c simultaneously.

/*2.8.2 Limitations on the Size of a Single DMA Transfer
The maximum length of the transfer is therefore typically 2 Mbytes minus the algorithmic block size.*/

typedef struct vmf_dce_handle_t VMF_DCE_HANDLE_T;
typedef struct vmf_dh_handle_t  VMF_DH_HANDLE_T;
typedef struct vmf_ec_handle_t VMF_EC_HANDLE_T;
typedef struct vmf_eddsa_handle_t VMF_EDDSA_HANDLE_T;
typedef struct vmf_sm2_handle_t VMF_SM2_HANDLE_T;

/*
 * DataCrypto operation flag
 */
typedef enum vmf_dce_op_flags {
    VMF_DCE_OP_ENCRYPT = 0,
    VMF_DCE_OP_DECRYPT = 1,
    VMF_DCE_OP_HASH = 2,
    VMF_DCE_OP_MACGEN = 3,
    VMF_DCE_OP_MACVERIFY = 4
} VMF_DCE_OP_FLAG;

/*
 * DataCrypto encrypto algo flag
 */
typedef enum vmf_dce_encrypt_algo {
    VMF_SYM_ALGO_NONE = 0,              // Not Used/Initialized

    // Hash algorithms
    VMF_SYM_ALGO_HASH = 10,             // Begin marker
    VMF_SYM_ALGO_HASH_SHA1,             // SHA-1
    VMF_SYM_ALGO_HASH_SHA224,           // SHA-224
    VMF_SYM_ALGO_HASH_SHA256,           // SHA-256
    VMF_SYM_ALGO_HASH_SHA384,           // SHA-384
    VMF_SYM_ALGO_HASH_SHA512,           // SHA-512
    VMF_SYM_ALGO_HASH_SM3,              // SM3
    VMF_SYM_ALGO_HASH_MAX,              // must be last

    // MAC algorithms
    VMF_SYM_ALGO_MAC = 20,              // Begin marker
    VMF_HMSHA1_RESERVED,
    VMF_HMSHA224_RESERVED,
    VMF_HMSHA256_RESERVED,
    VMF_HMSHA384_RESERVED,
    VMF_HMSHA512_RESERVED,
    VMF_HMSM3_RESERVED,
    VMF_SYM_ALGO_MAC_AES_CMAC,          // AES-CMAC
    VMF_SYM_ALGO_MAC_AES_CBC_MAC,       // AES-CBC-MAC
    VMF_ARCMAC_RESERVED,
    VMF_ARCBCMAC_RESERVED,
    VMF_SYM_ALGO_MAC_POLY1305,          // Poly1305
    VMF_SYM_ALGO_MAC_MAX,               // must be last

    // (Block)Cipher algorithms
    VMF_SYM_ALGO_CIPHER = 40,           // Begin marker
    VMF_SYM_ALGO_CIPHER_AES,            // AES
    VMF_SYM_ALGO_CIPHER_DES,            // DES
    VMF_SYM_ALGO_CIPHER_TRIPLE_DES,     // 3DES
    VMF_SYM_ALGO_CIPHER_CHACHA20,       // ChaCha20
    VMF_SYM_ALGO_CIPHER_SM4,            // SM4
    VMF_SYM_ALGO_CIPHER_ARIA,           // ARIA
    VMF_SYM_ALGO_CIPHER_MAX,            // must be last
} VMF_DCE_ENCRYPT_ALGO;

/*
 * DataCrypto encrypto mode flag
 */
typedef enum vmf_dce_encrypt_mode {
    VMF_SYM_MODE_NONE = 0,              // Not Used/Initialized

    // (Block)Cipher modes
    VMF_SYM_MODE_CIPHER = 30,           // Begin marker
    VMF_SYM_MODE_CIPHER_ECB,            // ECB
    VMF_SYM_MODE_CIPHER_CBC,            // CBC
    VMF_SYM_MODE_CIPHER_CTR,            // CTR
    VMF_ICM_RESERVED,
    VMF_F8_RESERVED,
    VMF_SYM_MODE_CIPHER_CCM,            // CCM
    VMF_SYM_MODE_CIPHER_XTS,            // XTS
    VMF_SYM_MODE_CIPHER_GCM,            // GCM
    VMF_SYM_MODE_CIPHER_CHACHA20_ENC,   // ChaCha20 Encrypt
    VMF_SYM_MODE_CIPHER_CHACHA20_AEAD,  // ChaCha20 AEAD
    VMF_SYM_MODE_CIPHER_WRAP,            // WRAP
    VMF_SYM_MODE_CIPHER_MAX,            // must be last
} VMF_DCE_ENCRYPT_MODE;

/*
 * DataCrypto gcm mode flag
 */
typedef enum vmf_dce_gcm_mode {
    VMF_SYM_MODE_GCM_NONE = 0,          // Not Used/Initialized

    // GCM modes
    VMF_GHASH_RESERVED = 40,
    VMF_HPREY00_RESERVED,
    VMF_HPREY0CALC_RESERVED,
    VMF_SYM_MODE_GCM_AUTO,              // Autonomous GCM operation (both H and Y0-encrypted calculated internally)
    VMF_SYM_MODE_GCM_MAX,               // must be last
} VMF_DCE_GCM_MODE;


/*
 * A data structure for DataCrypto
 */
typedef struct vmf_dce_state_t {
    unsigned char* pbySrcData;  // Plain text / Cipher text
    unsigned char* pbyDstData;  // Cipher text / Plain text
    unsigned char* pbyTagData;  // Tag data
    unsigned char* pbyAadData;  // Aad data
    unsigned char* pbyIVData;   // Only for GCM_NO_RANDOM_IV disabled.
    size_t  dwSrcDataSize;
    size_t* pdwDstDataSize;
    size_t* pdwTagDataSize;
    size_t  dwAadDataSize;
    size_t* pdwIVDataSize;
    int* pHashFrag;
    unsigned int bHashIsFinal;
    unsigned int bNoPadding;
} VMF_DCE_STATE_T;

/*
 * A data structure for DataCrypto initial config
 */
typedef struct vmf_dce_initopt_t {
    VMF_DCE_OP_FLAG eOpMode;
    VMF_DCE_ENCRYPT_ALGO eAlgorithm;
    VMF_DCE_ENCRYPT_MODE eMode;
    VMF_DCE_GCM_MODE eGcmMode;
    unsigned char* pbyKey;
    unsigned int dwKeylen;
    unsigned char* pbyIV;
    unsigned int dwIVlen;
    unsigned int dwTagSize;
    unsigned char* pbyNonce;
    unsigned int dwNoncelen;
    unsigned int dwBlockSize;
    unsigned int bUseKeyAsset;
    unsigned int bUseTokenTemp;
} VMF_DCE_INITOPT_T;

#define VMF_ASSETID_INVALID 0

typedef struct vmf_dh_state_t {
    unsigned char*  pbyPublicData;
    unsigned char*  pbyPrivateData;
    unsigned char*  pbyPeerPublicData;
    unsigned char*  pbyPeerPrivateData;
    unsigned char*  pbySharedSecret;
    unsigned int    dwPublicDataSize;
    unsigned int    dwPrivateDataSize;
    unsigned int    dwPeerPublicDataSize;
    unsigned int    dwPeerPrivateDataSize;
    unsigned int    dwSharedSecretSize;
    unsigned int dwLBits;
    unsigned int dwNBits;
    unsigned char* pbyP;
    unsigned int dwPLen;
    unsigned char* pbyQ;
    unsigned int dwQLen;
    unsigned char* pbyG;
    unsigned int dwGLen;
} VMF_DH_STATE_T;

typedef struct vmf_dh_initopt_t {
    unsigned int dwLBits;
    unsigned int dwNBits;
    unsigned char* pbyP;
    unsigned int dwPLen;
    unsigned char* pbyQ;
    unsigned int dwQLen;
    unsigned char* pbyG;
    unsigned int dwGLen;
    unsigned char*        pbyAssociatedData;
    unsigned int            dwAssociatedDataLen;
} VMF_DH_INITOPT_T;

typedef struct {
    unsigned int dwCurveBits;
    unsigned char* pbyP;
    unsigned int dwPLen;
    unsigned char* pbyA;
    unsigned int dwALen;
    unsigned char* pbyB;
    unsigned int dwBLen;
    unsigned char* pbyECPointX;
    unsigned int dwECPointXLen;
    unsigned char* pbyECPointY;
    unsigned int dwECPointYLen;
    unsigned char* pbyOrder;
    unsigned int dwOrderLen;
    unsigned char Cofactor;
} VMF_EC_CURVE_REC;

typedef struct vmf_ec_initopt_t {
    VMF_EC_CURVE_REC    tEcCurveRec;
    unsigned int            dwHashBits;
    unsigned char*        pbyAssociatedData;
    unsigned int            dwAssociatedDataLen;
} VMF_EC_INITOPT_T;

typedef struct vmf_ec_state_t {
    unsigned char* pbyPrivateKeyBlobData;
    unsigned int   dwPrivateKeyBlobSize;
    unsigned char* pbyPrivateData;
    unsigned int   dwPrivateDataSize;
    unsigned char* pbyPublicEccX;
    unsigned char* pbyPublicEccY;
    unsigned int   dwPublicEccSize;
    ///////SM2 Kex ////////////////////
    unsigned char* pbyPublicSM2KexEccX;
    unsigned char* pbyPublicSM2KexEccY;
    unsigned int   dwPublicSM2KexEccSize;
    //////////////////////////////////
    unsigned char* pbyMessageData;
    unsigned int   dwMessageSize;
    unsigned char* pbySignatureR;
    unsigned int   dwSignatureRSize;
    unsigned char* pbySignatureS;
    unsigned int   dwSignatureSSize;
    unsigned char* pbySharedSecret;
    unsigned int   dwSharedSecretSize;
    unsigned int   dwLBits;
    unsigned int   dwHashBits;
    unsigned int   bUsingPrivateKeyBlob;
    unsigned int   bCheckKeyPair;
    unsigned int   bIsEcdhKey;
    unsigned int   iSm2Mode;
} VMF_EC_STATE_T;

typedef struct vmf_eddsa_state_t {
    unsigned char* pbyPrivateKeyBlobData;
    unsigned int   dwPrivateKeyBlobSize;
    unsigned char*  pbyPrivateData;
    unsigned int    dwPrivateDataSize;
    unsigned char*  pbyPublicData;
    unsigned int    dwPublicDataSize;
    ///////x25519/////////////
    unsigned char*  pbyPeerPublicData;
    unsigned int    dwPeerPublicDataSize;
    ///////x25519/////////////
    unsigned char*  pbySharedSecret;
    unsigned int    dwSharedSecretSize;
    unsigned char*  pbyMessageData;
    unsigned char*  pbySignatureR;
    unsigned char*  pbySignatureS;
    unsigned int    dwMessageSize;
    unsigned int    dwSignatureRSize;
    unsigned int    dwSignatureSSize;
    unsigned int    bUsingPrivateKeyBlob;
} VMF_EDDSA_STATE_T;


typedef struct vmf_sm2_initopt_t {
    unsigned char*  pbyAssociatedData;
    unsigned int    dwAssociatedDataLen;
    VMF_EC_CURVE_REC    tSm2CurveRec;
} VMF_SM2_INITOPT_T;

typedef struct {
    unsigned char* pbyPrivateKeyBlobData;
    unsigned int   dwPrivateKeyBlobSize;
    unsigned char* pbyPrivateData;
    unsigned int   dwPrivateDataSize;
    unsigned char* pbyPublicX;
    unsigned char* pbyPublicY;
    unsigned int   dwPublicSize;
    unsigned char*  pbyPeerPublicX;
    unsigned char*  pbyPeerPublicY;
    unsigned int    dwPeerPublicSize;
    unsigned char*  pbySharedSecret;
    unsigned int    dwSharedSecretSize;

    unsigned char * pbyUserIdentity;
    unsigned int dwUserIdentityLen;

    unsigned char * pbyMessageData;
    unsigned int dwMessageSize;
    /*For sign/verify*/
    unsigned char * pbySignatureR;
    unsigned int    dwSignatureRSize;
    unsigned char * pbySignatureS;
    unsigned int    dwSignatureSSize;
    /*For wrap/unwrap*/
    unsigned char * pbyWrappedData;
    unsigned int dwWrappedDataBytes;
} VMF_SM2_STATE_T;

typedef struct
{
    uint8_t Key[2*(256/8)];             // AES_CMAC [256/8] + AES-CTR [256/8] key
    unsigned int KeySize;               // Key size in bytes
    uint8_t AD_Buffer[4096];            // Common buffer associated Data (labels)
    uint8_t * AD_List[9];               // Associated Data (label) array
    unsigned int AD_ListCount;          // Number of labels in the AD_List
    unsigned int Verbose;                       // Verbose setting
} VMF_AESSIV_Context;

/* Discard const qualifier from pointer */
static inline void *sfzutf_discard_const(const void * Ptr_p)
{
    union {
        const void * c_p;
        void * n_p;
    } Conversion;

    Conversion.c_p = Ptr_p;
    return Conversion.n_p;
}

/**
 * @brief Function to initialize ddk130 driver handle.
 *
 * @return Success: 0  Fail: negative integer.
 */
int VMF_Driver130_Init(void);

/**
 * @brief Function to exit ddk130 driver handle.
 */
void VMF_Driver130_Exit(void);

/**
 * @brief Function to initialize datacrypto handle.
 *
 * @param[in] ptInitOpt Initial options for DCE handle.
 * @return The handle of DCE handle.
 */
VMF_DCE_HANDLE_T* VMF_DCE_Init(const VMF_DCE_INITOPT_T* ptInitOpt);

/**
 * @brief Function to release datacrypto handle.
 *
 * @param[in] ptHandle The datacrypto handle.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_DCE_Release(VMF_DCE_HANDLE_T* ptHandle);

/**
 * @brief Function to allocate output buffer.
 *
 * @param[in] dwSize The original data size of output buffer.
 * @param[in] dwBlockSize The block size of current cipher algorithm.
 * @return The output data buffer.
 */
unsigned char * VMF_DCE_AllocDstDataBuff(size_t dwSize, size_t dwBlockSize);

/**
 * @brief Function to Free output buffer.
 *
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_FreeDstDataBuff(unsigned char *pbyDstData);

/**
 * @brief Function to process datacrypto one frame for update.
 *
 * @param[in] pHandle The handle of datacrypto.
 * @param[in] ptState The state of datacrypto.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_ProcessOneFrame_Update(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

/**
 * @brief Function to process datacrypto one frame for final.
 *
 * @param[in] pHandle The handle of datacrypto.
 * @param[in] ptState The state of datacrypto.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_ProcessOneFrame_Final(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

/**
 * @brief Function to process datacrypto one frame for wrap.
 *
 * @param[in] pHandle The handle of datacrypto.
 * @param[in] ptState The state of datacrypto.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_ProcessOneFrame_Wrap(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

// Deprecated
/**
 * @brief Function to process datacrypto one frame.
 *
 * @param[in] pHandle The handle of datacrypto.
 * @param[in] ptState The state of datacrypto.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_ProcessOneFrame(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

/**
 * @brief Function to process authenticated encryption one frame.
 *
 * @param[in] pHandle The handle of datacrypto.
 * @param[in] ptState The state of datacrypto.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DCE_AE_ProcessOneFrame(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

/**
 * @brief Function to initialize Diffie-Hellman handle.
 *
 * @param[in] ptInitOpt Initial options for DH handle.
 * @return The handle of DH handle.
 */
VMF_DH_HANDLE_T* VMF_DH_Init(const VMF_DH_INITOPT_T* ptInitOpt);

/**
 * @brief Function to Generate key for Diffie-Hellman.
 *
 * @param[in] ptHandle DH handle.
 * @param[in] ptState The state of DH.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DH_GenKeyPair(VMF_DH_HANDLE_T* ptHandle, VMF_DH_STATE_T *ptState);

/**
 * @brief Function to Compute key for Diffie-Hellman.
 *
 * @param[in] ptHandle DH handle.
 * @param[in] ptState The state of DH.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DH_Compute_Key(VMF_DH_HANDLE_T* ptHandle, VMF_DH_STATE_T *ptState);

/**
 * @brief Function to release Diffie-Hellman handle.
 *
 * @param[in] ptHandle DH handle.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_DH_Release(VMF_DH_HANDLE_T* ptHandle);

/**
 * @brief Function to initialize Elliptic curve handle.
 * @param[in] ptInitOpt Initial options for EC handle.
 * @return The handle of EC handle.
 */
VMF_EC_HANDLE_T* VMF_EC_Init(const VMF_EC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to Generate shared secret for Elliptic curve DH handle.
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] The peer public key X.
 * @param[in] The peer public key Y.
 * @param[in] The size of the peer public key.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDH_Compute_Key(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T *ptState, unsigned char* pOutSidePubX, unsigned char* pOutSidePubY, unsigned int pOutSidePubSize);

/**
 * @brief Function to Generate key for Elliptic curve handle.
 * @param[in] ptHandle The handle of EC handle.
 * @param[inout] ptState The state of EC.
    * @param[in] pbyPublicEccX Public key EC x component, shall be allocated externally.
    * @param[in] dwPublicEccXSize Public key EC x component size, shall be assigned externally.
    * @param[in] pbyPublicEccY Public key EC y component, shall be allocated externally.
    * @param[in] dwPublicEccYSize Public key EC y component size, shall be assigned externally.
    * @param[out] pbyPrivateData Private key data, will be allocated inside the function on success.
    * @param[out] dwPrivateDataSize Private key data size, will be assigned inside the function on success.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDSA_GenKeyPair(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T *ptState);

/**
 * @brief Function to compute public key for Elliptic curve handle.
 * @param[in] ptHandle The handle of EC handle.
 * @param[inout] ptState The state of EC.
    * @param[in] pbyPrivateData Private key data, shall be allocated externally.
    * @param[in] dwPrivateDataSize Private key data size, shall be assigned externally.
    * @param[out] pbyPublicEccX Public key EC x component, shall be allocated externally.
    * @param[out] dwPublicEccXSize Public key EC x component size, shall be assigned externally.
    * @param[out] pbyPublicEccY Public key EC y component, shall be allocated externally.
    * @param[out] dwPublicEccYSize Public key EC y component size, shall be assigned externally.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EC_GenPubKey(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T *ptState);

/**
 * @brief Function to do sign with hash for EC.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[inout] ptState The state of EC.
    * @param[in] pbyMessageData Message data, shall be allocated externally.
    * @param[in] dwMessageSize Message data size, shall be assigned externally.
    * @param[out] pbySignatureR Signature component r, will be allocated inside the function on success.
    * @param[out] dwSignatureRSize Signature component r size, will be assigned inside the function on success.
    * @param[out] pbySignatureS Signature component s, will be allocated inside the function on success.
    * @param[out] dwSignatureSSize Signature component s size, will be assigned inside the function on success.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDSA_Sign(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T* ptState);

/**
 * @brief Function to do sign for EC.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[inout] ptState The state of EC.
    * @param[in] pbyMessageData Message data, shall be allocated externally.
    * @param[in] dwMessageSize Message data size, shall be assigned externally.
    * @param[out] pbySignatureR Signature component r, will be allocated inside the function on success.
    * @param[out] dwSignatureRSize Signature component r size, will be assigned inside the function on success.
    * @param[out] pbySignatureS Signature component s, will be allocated inside the function on success.
    * @param[out] dwSignatureSSize Signature component s size, will be assigned inside the function on success.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDSA_Do_Sign(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T* ptState);

/**
 * @brief Function to do verify with hash for EC.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptState The state of EC.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDSA_Verify(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T* ptState);

/**
 * @brief Function to do verify for EC.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptState The state of EC.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_ECDSA_Do_Verify(VMF_EC_HANDLE_T* ptHandle, VMF_EC_STATE_T* ptState);

/**
 * @brief Function to release Elliptic curve handle.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EC_Release(VMF_EC_HANDLE_T* ptHandle);

/**
 * @brief Function to initialize Edwards-curve handle. Note that initialization structure is shared with Elliptic curve.
 * @param[in] ptInitOpt Initial options for EdDSA handle.
 * @return The handle of EdDSA handle.
 */
VMF_EDDSA_HANDLE_T* VMF_EdDSA_Init(const VMF_EC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to Generate key for Edwards-curve handle.
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptEDDSAState The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EdDSA_Keygen(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T *ptEDDSAState);

/**
 * @brief Function to generate public key corresponding to private key for Edwards-curve.
 *
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptEDDSAState The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EdDSA_GenPublicKey(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T *ptEDDSAState);

/**
 * @brief Function to do sign for Edwards-curve.
 *
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptState The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EdDSA_Do_Sign(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T* ptState);

/**
 * @brief Function to do verify for Edwards-curve.
 *
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptState The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EdDSA_Do_Verify(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T* ptState);

/**
 * @brief Function to release Edwards-curve handle.
 *
 * @param[in] ptHandle The handle of EdDSA handle.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_EdDSA_Release(VMF_EDDSA_HANDLE_T* ptHandle);

/**
 * @brief Function to initialize x25519 key exchange handle.
 * @param[in] ptInitOpt Initial options for EC handle.
 * @return The handle of EdDSA handle.
 */
VMF_EDDSA_HANDLE_T* VMF_x25519_Init(const VMF_EC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to Generate key pair for x25519 handle.
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptEDDSAState The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_x25519_Keygen(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T *ptEDDSAState);

/**
 * @brief Function to Generate shared secret for x25519 key exchange.
 * @param[in] ptHandle The handle of EdDSA handle.
 * @param[in] ptState  The state of EdDSA.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_x25519_Compute_Key(VMF_EDDSA_HANDLE_T* ptHandle, VMF_EDDSA_STATE_T *ptState);

/**
 * @brief Function to release x25519 handle.
 *
 * @param[in] ptHandle The handle of EdDSA handle.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_x25519_Release(VMF_EDDSA_HANDLE_T* ptHandle);

/**
 * @brief Function to initialize SM2 handle.
 * @param[in] ptInitOpt Initial options for SM2 handle.
 * @return The handle of EC handle.
 */
VMF_EC_HANDLE_T* VMF_SM2_Init(const VMF_SM2_INITOPT_T* ptInitOpt);

/**
 * @brief Function to Generate key pair for SM2 handle.
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptState The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_GenKeyPair(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T *ptState);

/**
 * @brief Function to Generate shared secret for SM2 Kex.
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptState  The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Compute_Key(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T *ptState);

/**
 * @brief Function to do sign (hash) for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Do_Sign(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to do verify (hash) for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Do_Verify(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to sign for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Sign(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to verify for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Verify(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to wrap for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Wrap(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to unwrap for SM2.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @param[in] ptSM2State The state of SM2.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Unwrap(VMF_EC_HANDLE_T* ptHandle, VMF_SM2_STATE_T* ptSM2State);

/**
 * @brief Function to release SM2 handle.
 *
 * @param[in] ptHandle The handle of EC handle.
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM2_Release(VMF_EC_HANDLE_T* ptHandle);

/**
 * @brief Function to initialize SM4 wrap handle.
 *
 * @param[in] ptInitOpt The context of VMF_DCE_INITOPT_T
 * @return The handle of DCE handle.
 */
VMF_DCE_HANDLE_T*  VMF_SM4_Wrap_Init(const VMF_DCE_INITOPT_T* ptInitOpt);

/**
 * @brief Function to do key wrap/unwrap for SM4
 *
 * @param[in] ptHandle The context of VMF_DCE_HANDLE_T
 * @param[in] ptState The context of VMF_DCE_STATE_T
 * @return Success: 0 Fail: negative integer.
 */
int VMF_SM4_Wrap(VMF_DCE_HANDLE_T* ptHandle, VMF_DCE_STATE_T *ptState);

#if 0
/**
 * @brief Function to reset/clear all dynamic asset store;
 *
 * @return Success: 0 Fail: negative integer.
 */
int VMF_AssetStoreReset(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
