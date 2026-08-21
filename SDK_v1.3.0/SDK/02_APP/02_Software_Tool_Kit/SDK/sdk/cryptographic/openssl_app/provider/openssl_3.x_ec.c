/*
 *******************************************************************************
 *  Copyright (c) 2010-2024 VATICS(KNERON) Inc. All rights reserved.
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
 *  | VATICS(KNERON) INC.                                             |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <openssl/provider.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/params.h>
#include <openssl/core_names.h>

#define OSSL_PKEY_PARAM_PUB_KEY             "pub"
#define OSSL_PKEY_PARAM_PRIV_KEY            "priv"
#define OSSL_PKEY_PARAM_EC_ECDH_KEY            "ECDHKey"

#define DEFAULT_PRIVKEY_FILE_NAME	            "ecdsa_private_key.txt"
#define DEFAULT_PRIVKEYBLOB_FILE_NAME	        "ecdsa_private_keyblob.txt"
#define DEFAULT_PUBKEY_FILE_NAME	            "ecdsa_public_key.txt"
#define DEFAULT_INPUT_FILE_NAME	            "ecdsa_input.txt"
#define DEFAULT_SIGNATURE_FILE_NAME            "ecdsa_signature.txt"
#define DEFAULT_SHARED_SECRET_FILE_NAME	    "ecdh_sharedsecret.txt"

#define MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1          1
#define MODE_ECDSA_DEBUG_MODE_KEYGEN_2                 2
#define MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_3            3
#define MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_RAW_4        4
#define MODE_ECDSA_KEYGEN_5                            5
#define MODE_ECDH_KEYGEN_6                             6
#define MODE_ECDH_GENERATE_SHARE_SECRET_7              7
#define MODE_ECDSA_DO_SIGN_8                           8
#define MODE_ECDSA_DO_VERIFY_9                         9

#define MODE_EDDSA_KEYGEN_10                          10
#define MODE_EDDSA_DO_SIGN_11                         11
#define MODE_EDDSA_DO_VERIFY_12                       12

static void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m \n");
    //printf("      1: (Debug mode) Generate key and do sign and verify simultaneously. \n");
    //printf("      2: (Debug mode) Only generate private_key_blob/public_key and save into correspond files.\n");
    //printf("      3: (Debug mode) Read private_key_blob/public_key from correspond files and do sign and verify.\n");
    //printf("      4: (Debug mode) Read private_key/public_key from correspond files and do sign and verify.\n");
    //printf("      5: (Debug mode) Generated two key pairs ec_key and do ECDH key exchange to generate shared secret.\n");
    printf("      5: Generate ECDSA private_key_blob/public_key(PEM) and save to correspond files.\n");
    printf("      6: Generate ECDH private_key_blob/public_key(PEM) and save to correspond files.\n");
    printf("      7: Read ECDH private key blob and public PEER key, then generate shared secret and save to correspond file.\n");
    //printf("      7: Generate ECDSA/ECDH private_key_blob/public_key(PEM) and save to correspond files.\n");
    printf("      8: Read input file and ECDSA private key blob, then do sign and save signature into correspond file.\n");
    printf("      9: Read input file, public key(PEM) and generated signature file, then do verification.\n");
    printf("     10: Generate EdDSA private_key_blob/public_key(PEM) and save to correspond files.\n");
    printf("     11: Read input file and EdDSA private key blob, then do sign and save signature into correspond file.\n");
    printf("     12: Read input file, public key(PEM) and generated signature file, then do EdDSA verification.\n");
    printf("-c (select curve type, NOT for mode 9, 10, 11, 12) 3:SECP160r1, 4:NIST_SECP192, 5:NIST_SECP224, 6:NIST_SECP256, 7:NIST_SECP384, 8:NIST_SECP521 \n");
    printf("-i plain_text_file(for mode 8, 9, 11, 12) -k private_keyblob_file -K public_key_PEM_file \n");
    printf("-s signature_file(for mode 8, 9, 11, 12) -x shared_secret_file(only for mode 7) -e provider_library_path -n provider_name\n");
}

static int curve_type_to_NID(int curve_type)
{
    switch(curve_type)
    {
        case 1:
            return NID_secp128r1;
        case 2:
            return NID_secp128r2;
        case 3:
            return NID_secp160r1;
        case 4:
            return NID_secp192k1;
        case 5:
            return NID_secp224r1;
        case 6:
            return NID_secp256k1;
        case 7:
            return NID_secp384r1;
        case 8:
            return NID_secp521r1;
        default:
            return -1;
    }
}

int main(int argc, char** argv) 
{
    OSSL_PARAM params_ecmode[2];
    EVP_PKEY *pKey = NULL, *pPeerKey = NULL, *params = NULL;
    unsigned char *pszInputText = NULL;
    unsigned char *pSecret = NULL;
    size_t secret_len = 0, ori_secretLen = 0, sig_len = 0;
    EVP_PKEY_CTX *pctx = NULL, *kctx = NULL, *ctx = NULL;
    int curve_type = 0;
    int iInputFileDataSize = 0;
    int ret = 0;
    int mode = 0;
    int curve = 0;
    int ch = -1;
    OSSL_LIB_CTX *libctx = NULL;
    OSSL_PROVIDER *prov = NULL;
    FILE *fpInput = NULL, *fpSign = NULL, *fpShareSecret = NULL;
    FILE *fpPrivKey = NULL, *fpPubKey = NULL;
    char *szProviderPath = NULL, *szProviderName = NULL;
    char *szInputPath = NULL, *szPublicKeyPath = NULL, *szPrivateKeyPath = NULL, *szSignaturePath = NULL, *szSharedSecretPath = NULL;
    BIGNUM *pBNPrivateKey = NULL;
    unsigned int dwPrivateKeyBlobSize = 0;
    unsigned char *pPrivkeyBlob = NULL;
    unsigned char *pSignature = NULL;

    while ((ch = getopt(argc, argv, "m:i:c:k:K:s:x:e:n:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 'i':
                szInputPath = strdup(optarg);
                break;
            case 'c':
                curve_type = atoi(optarg);
                break;
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
                break;
            case 's':
                szSignaturePath = strdup(optarg);
                break;
            case 'x':
                szSharedSecretPath = strdup(optarg);
                break;
            case 'e':
                szProviderPath = strdup(optarg);
                break;
            case 'n':
                szProviderName = strdup(optarg);
                break;
            case 'h':
            default:
                help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if(mode < MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1 || mode > MODE_EDDSA_DO_VERIFY_12) {
        printf("Mode setting error. Must be 1~12.\n");
        exit(EXIT_FAILURE);
    }

    if (!OPENSSL_init_crypto(OPENSSL_INIT_LOAD_CONFIG, NULL)) 
    	printf("OPENSSL_init_crypto fail!!!!\n");

    if (szProviderPath != NULL) {
        if(szProviderName == NULL) {
            printf("Provider name NOT provided!\n");
            return 0;
        }
        printf("load provider !!!!, path = %s\n", szProviderPath);
        OSSL_PROVIDER_set_default_search_path(libctx, szProviderPath);
        prov = OSSL_PROVIDER_load(libctx, szProviderName);
        if(prov == NULL)
            printf("OSSL_PROVIDER_load fail\n");
        //=======================================================
    }

    if((mode == MODE_ECDSA_KEYGEN_5) || (mode == MODE_ECDH_KEYGEN_6)) {
        int isEcdhKey = 0;
        if(mode == MODE_ECDH_KEYGEN_6)
            isEcdhKey = 1;

        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_EC, NULL);
        if (!pctx) {
            printf("EVP_PKEY_CTX_new_id fail\n");
        }

        if (EVP_PKEY_paramgen_init(pctx) <= 0)
            printf("EVP_PKEY_paramgen_init fail\n");

        curve = curve_type_to_NID(curve_type);

        if (EVP_PKEY_CTX_set_ec_paramgen_curve_nid(pctx, curve) <= 0)
            printf("EVP_PKEY_CTX_set_ec_paramgen_curve_nid fail\n");

        if (EVP_PKEY_paramgen(pctx, &params) <= 0) {
            printf("EVP_PKEY_paramgen fail\n");
        }

        kctx = EVP_PKEY_CTX_new(params, NULL);
        if (!kctx)
            printf("EVP_PKEY_CTX_new fail\n");

        if(!EVP_PKEY_keygen_init(kctx)) {
            printf("EVP_PKEY_keygen_init fail\n");
        };

        params_ecmode[0] = OSSL_PARAM_construct_int(OSSL_PKEY_PARAM_EC_ECDH_KEY, &isEcdhKey);
        params_ecmode[1] = OSSL_PARAM_construct_end();
        if(!EVP_PKEY_CTX_set_params(kctx, params_ecmode)){
            printf("EVP_PKEY_CTX_set_params error!!!!!!!11\n");
        }

        if (EVP_PKEY_keygen(kctx, &pKey) <= 0){
            printf("EVP_PKEY_keygen error.\n");
            goto err;
        }

        pBNPrivateKey = BN_new();
        if(EVP_PKEY_get_bn_param(pKey, OSSL_PKEY_PARAM_PRIV_KEY, &pBNPrivateKey) <= 0) {
            printf("EVP_PKEY_get_bn_param with OSSL_PKEY_PARAM_PRIV_KEY failed.\n");
            goto err;
        }
        dwPrivateKeyBlobSize = BN_num_bytes(pBNPrivateKey);
        pPrivkeyBlob = OPENSSL_zalloc(sizeof(char) * dwPrivateKeyBlobSize);
        BN_bn2bin(pBNPrivateKey, pPrivkeyBlob);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(pPrivkeyBlob, sizeof(char), dwPrivateKeyBlobSize, fpPrivKey);
        if(mode == MODE_ECDSA_KEYGEN_5) {
            printf("ECDSA Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        } else if(mode == MODE_ECDH_KEYGEN_6) {
            printf("ECDH Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        }
        fclose(fpPrivKey);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        if (PEM_write_PUBKEY(fpPubKey, pKey) < 1) {
            printf("PEM_write_PUBKEY failed.\n");
            fclose(fpPubKey);
            goto err;
        } else {
            if(mode == MODE_ECDSA_KEYGEN_5) {
                printf("ECDSA public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
            } else if(mode == MODE_ECDH_KEYGEN_6) {
                printf("ECDH public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
            }
        }

        fclose(fpPubKey);
    }

    if(mode == MODE_ECDH_GENERATE_SHARE_SECRET_7) {
        int iPrivateBlobFileSize = 0;

        pctx = EVP_PKEY_CTX_new_from_name(NULL, "EC", NULL);
        if(pctx == NULL){
            printf("EVP_PKEY_CTX_new_from_name failed.\n");
            goto err;
        }

        curve = curve_type_to_NID(curve_type);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key is NOT available.\n ");
            goto err;
        }

        fseek(fpPrivKey, 0L, SEEK_END);
        if ((iPrivateBlobFileSize = ftell(fpPrivKey)) == -1) {
            printf("Read Private Key blob file size error.\n ");
            fclose(fpPrivKey);
            goto err;
        }
        rewind(fpPrivKey);

        pPrivkeyBlob = OPENSSL_zalloc(sizeof(char) * (iPrivateBlobFileSize+1));

        if(!pPrivkeyBlob) {
            goto err;
        }

        memset(pPrivkeyBlob, 0, (iPrivateBlobFileSize+1));
        ret = fread(pPrivkeyBlob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
        if (ret == 0) {
            printf("Read priv_keyblob fail\n");
        }

        if(EVP_PKEY_fromdata_init(pctx) <= 0) {
            printf("EVP_PKEY_fromdata_init failed.\n");
            goto err;
        }

        OSSL_PARAM params[3];
        params[0] = OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME, (char*)OBJ_nid2sn(curve), 0);
        params[1] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
        params[2] = OSSL_PARAM_construct_end();

        if(EVP_PKEY_fromdata(pctx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
            printf("EVP_PKEY_fromdata failed.\n");
            goto err;
        }

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("Public key file is NOT available.\n ");
            goto err;
        }

        if ((pPeerKey = PEM_read_PUBKEY(fpPubKey, NULL, NULL, NULL)) == NULL) {
            printf("Error reading public key.\n");
            goto err;
        }

        if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if (EVP_PKEY_derive_init(ctx) != 1) {
            printf("EVP_PKEY_derive_init error.\n");
            goto err;
        }

        if (EVP_PKEY_derive_set_peer(ctx, pPeerKey) != 1) {
            printf("EVP_PKEY_derive_set_peer error. \n");
            goto err;
        }

        if (EVP_PKEY_derive(ctx, NULL, &ori_secretLen) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(ori_secretLen > 0) {
            secret_len = ori_secretLen;
            pSecret = (unsigned char*)OPENSSL_zalloc(1 * secret_len);
        }

        if(pSecret == NULL) {
            printf("Allocate pSecret failed.\n");
            goto err;
        }

        if (EVP_PKEY_derive(ctx, pSecret, &secret_len) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(szSharedSecretPath == NULL) {
            fpShareSecret = fopen (DEFAULT_SHARED_SECRET_FILE_NAME,"wb");
        } else {
            fpShareSecret = fopen (szSharedSecretPath,"wb");
        }

        fwrite(pSecret, sizeof(char), ori_secretLen, fpShareSecret);
        printf("shared secret has been save to %s.\n", (szSharedSecretPath!=NULL)?szSharedSecretPath:DEFAULT_SHARED_SECRET_FILE_NAME);
        fclose(fpShareSecret);
    }

    if(mode == MODE_ECDSA_DO_SIGN_8) {
        int iPrivateBlobFileSize = 0;

        pctx = EVP_PKEY_CTX_new_from_name(NULL, "EC", NULL);
        if(pctx == NULL){
            printf("EVP_PKEY_CTX_new_from_name failed.\n");
            goto err;
        }

        curve = curve_type_to_NID(curve_type);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key is NOT available.\n ");
            goto err;
        }

        fseek(fpPrivKey, 0L, SEEK_END);
        if ((iPrivateBlobFileSize = ftell(fpPrivKey)) == -1) {
            printf("Read Private Key blob file size error.\n ");
            fclose(fpPrivKey);
            goto err;
        }
        rewind(fpPrivKey);

        pPrivkeyBlob = OPENSSL_zalloc(sizeof(char) * (iPrivateBlobFileSize+1));

        if(!pPrivkeyBlob) {
            goto err;
        }

        memset(pPrivkeyBlob, 0, (iPrivateBlobFileSize+1));
        ret = fread(pPrivkeyBlob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
        if (ret == 0) {
            printf("Read priv_keyblob fail\n");
        }

        if(EVP_PKEY_fromdata_init(pctx) <= 0) {
            printf("EVP_PKEY_fromdata_init failed.\n");
            goto err;
        }

        OSSL_PARAM params[3];
        params[0] = OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME, (char*)OBJ_nid2sn(curve), 0);
        params[1] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
        params[2] = OSSL_PARAM_construct_end();

        if(EVP_PKEY_fromdata(pctx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
            printf("EVP_PKEY_fromdata failed.\n");
            goto err;
        }

        // Load plain text
        if(szInputPath == NULL) {
            fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
        } else {
            fpInput = fopen (szInputPath,"rb");
        }

        if(fpInput == NULL) {
            printf("Input file is NOT available.\n ");
            goto err;
        }

        fseek(fpInput, 0L, SEEK_END);
        if ((iInputFileDataSize = ftell(fpInput)) == -1) {
            printf("Read input file size error.\n ");
            fclose(fpInput);
            goto err;
        }
        rewind(fpInput);

        pszInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pszInputText) {
            memset(pszInputText, 0, (iInputFileDataSize+1));
            ret = fread(pszInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pszInputText fail\n");
                goto err;
            }
        } else {
            printf("Allocate pszInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign_init(ctx) <= 0) {
            printf("EVP_PKEY_sign_init failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, NULL, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("Failed to get signature length.\n");
            goto err;
        }

        if((pSignature = OPENSSL_zalloc(sig_len)) == NULL) {
            printf("OPENSSL_zalloc signature failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, pSignature, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("EVP_PKEY_sign failed.\n");
            goto err;
        }

        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
        } else {
            fpSign = fopen (szSignaturePath,"wb");
        }

        fwrite(pSignature, sizeof(char), sig_len, fpSign);
        printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
        fclose(fpSign);
    }

    if(mode == MODE_ECDSA_DO_VERIFY_9) {
        int iSignatureFileDataSize = 0;
        size_t dwSignatureLen = 0;

        if(curve_type != 0) {
            printf("Error: No need to indicate curve type in ECDSA verify mode.\n");
            goto err;
        }

        // Load plain text
        if(szInputPath == NULL) {
            fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
        } else {
            fpInput = fopen (szInputPath,"rb");
        }

        if(fpInput == NULL) {
            printf("Input file is NOT available.\n ");
            goto err;
        }

        fseek(fpInput, 0L, SEEK_END);
        if ((iInputFileDataSize = ftell(fpInput)) == -1) {
            printf("Read input file size error.\n ");
            fclose(fpInput);
            goto err;
        }
        rewind(fpInput);

        pszInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pszInputText) {
            memset(pszInputText, 0, (iInputFileDataSize+1));
            ret = fread(pszInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pszInputText fail\n");
                goto err;
            }
        } else {
            printf("Allocate pszInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("Public key file is NOT available.\n ");
            goto err;
        }

        if ((pKey = PEM_read_PUBKEY(fpPubKey, NULL, NULL, NULL)) == NULL) {
            printf("Error reading public key.\n");
            goto err;
        }


        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"rb");
        } else {
            fpSign = fopen (szSignaturePath,"rb");
        }

        if(fpSign == NULL) {
            printf("Signature file is NOT available.\n ");
            goto err;
        }

        fseek(fpSign, 0L, SEEK_END);
        if ((iSignatureFileDataSize = ftell(fpSign)) == -1) {
            printf("Read signature file size error.\n ");
            fclose(fpSign);
            goto err;
        }
        rewind(fpSign);

        pSignature = OPENSSL_malloc(sizeof(char) * (iSignatureFileDataSize+1));
        if (pSignature) {
            memset(pSignature, 0, (iSignatureFileDataSize+1));
            ret = fread(pSignature, sizeof(char), (iSignatureFileDataSize+1), fpSign);
            if (ret == 0) {
                printf("Read pSignature fail\n");
                goto err;
            }
        } else {
            printf("Allocate pSignature failed !\n");
            goto err;
        }

        dwSignatureLen = (size_t)iSignatureFileDataSize;
        fclose(fpSign);

       if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_verify_init(ctx) <= 0) {
            printf("EVP_PKEY_verify_init failed.\n");
            goto err;
        }

        ret = EVP_PKEY_verify(ctx, pSignature, dwSignatureLen, pszInputText, iInputFileDataSize);

        if(ret == 1) {
            printf("ECDSA verify PASS.\n");
        } else if(ret == 0) {
            printf("ECDSA verify FAIL.\n");
        } else if (ret < 0) {
            printf("ECDSA verify ERROR.\n");
        }
    }

    if(mode == MODE_EDDSA_KEYGEN_10) {
        if(curve_type != 0) {
            printf("Error: No need to indicate curve type in ALL EDDSA mode.\n");
            goto err;
        }

        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
        if (!pctx) {
            printf("EVP_PKEY_CTX_new_id fail\n");
        }

        // Do keygen
        if(EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("EVP_PKEY_keygen_init failed.\n");
            goto err;
        }

        if(EVP_PKEY_keygen(pctx, &pKey) <= 0) {
            printf("EVP_PKEY_keygen failed.\n");
            goto err;
        } else {
            printf("Private key blob and public key generate successfully.\n");
        }

        // Get the size of generated private key blob.
        if(EVP_PKEY_get_octet_string_param(pKey, OSSL_PKEY_PARAM_PRIV_KEY, NULL, 0, (size_t *)&dwPrivateKeyBlobSize) <= 0) {
            printf("EVP_PKEY_get_octet_string_param with OSSL_PKEY_PARAM_PRIV_KEY failed.\n");
            goto err;
        }

        if(dwPrivateKeyBlobSize <= 0) {
            printf("Size returned by EVP_PKEY_get_octet_string_param with OSSL_PKEY_PARAM_PRIV_KEY is incorrect.\n");
            goto err;
        }

        pPrivkeyBlob = OPENSSL_zalloc(sizeof(char) * dwPrivateKeyBlobSize);

        // Get generated private key blob.
        if (EVP_PKEY_get_octet_string_param(pKey, OSSL_PKEY_PARAM_PRIV_KEY, pPrivkeyBlob, dwPrivateKeyBlobSize, NULL) <= 0) {
            printf("Get private key from EVP_PKEY_get_octet_string_param with OSSL_PKEY_PARAM_PRIV_KEY failed.\n");
            goto err;
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(pPrivkeyBlob, sizeof(char), dwPrivateKeyBlobSize, fpPrivKey);
        printf("EDDSA Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        fclose(fpPrivKey);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        if (PEM_write_PUBKEY(fpPubKey, pKey) < 1) {
            printf("PEM_write_PUBKEY failed.\n");
            fclose(fpPubKey);
            goto err;
        } else {
            printf("EDDSA public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
        }

        fclose(fpPubKey);
    }

    if(mode == MODE_EDDSA_DO_SIGN_11) {
        int iPrivateBlobFileSize = 0;

        if(curve_type != 0) {
            printf("Error: No need to indicate curve type in ALL EDDSA mode.\n");
            goto err;
        }

        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
        if (!pctx) {
            printf("EVP_PKEY_CTX_new_id fail\n");
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key is NOT available.\n ");
            goto err;
        }

        fseek(fpPrivKey, 0L, SEEK_END);
        if ((iPrivateBlobFileSize = ftell(fpPrivKey)) == -1) {
            printf("Read Private Key blob file size error.\n ");
            fclose(fpPrivKey);
            goto err;
        }
        rewind(fpPrivKey);

        pPrivkeyBlob = OPENSSL_zalloc(sizeof(char) * (iPrivateBlobFileSize+1));

        if(!pPrivkeyBlob) {
            goto err;
        }

        memset(pPrivkeyBlob, 0, (iPrivateBlobFileSize+1));
        ret = fread(pPrivkeyBlob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
        if (ret == 0) {
            printf("Read priv_keyblob fail\n");
        }

        if(EVP_PKEY_fromdata_init(pctx) <= 0) {
            printf("EVP_PKEY_fromdata_init failed.\n");
            goto err;
        }

        OSSL_PARAM params[2];
        params[0] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
        params[1] = OSSL_PARAM_construct_end();

        if(EVP_PKEY_fromdata(pctx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
            printf("EVP_PKEY_fromdata failed.\n");
            goto err;
        }

        // Load plain text
        if(szInputPath == NULL) {
            fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
        } else {
            fpInput = fopen (szInputPath,"rb");
        }

        if(fpInput == NULL) {
            printf("Input file is NOT available.\n ");
            goto err;
        }

        fseek(fpInput, 0L, SEEK_END);
        if ((iInputFileDataSize = ftell(fpInput)) == -1) {
            printf("Read input file size error.\n ");
            fclose(fpInput);
            goto err;
        }
        rewind(fpInput);

        pszInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pszInputText) {
            memset(pszInputText, 0, (iInputFileDataSize+1));
            ret = fread(pszInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pszInputText fail\n");
                goto err;
            }
        } else {
            printf("Allocate pszInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign_init(ctx) <= 0) {
            printf("EVP_PKEY_sign_init failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, NULL, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("Failed to get signature length.\n");
            goto err;
        }

        if((pSignature = OPENSSL_zalloc(sig_len)) == NULL) {
            printf("OPENSSL_zalloc signature failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, pSignature, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("EVP_PKEY_sign failed.\n");
            goto err;
        }

        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
        } else {
            fpSign = fopen (szSignaturePath,"wb");
        }

        fwrite(pSignature, sizeof(char), sig_len, fpSign);
        printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
        fclose(fpSign);
    }

    if(mode == MODE_EDDSA_DO_VERIFY_12) {
        int iSignatureFileDataSize = 0;
        size_t dwSignatureLen = 0;

        if(curve_type != 0) {
            printf("Error: No need to indicate curve type in ECDSA verify mode.\n");
            goto err;
        }

        // Load plain text
        if(szInputPath == NULL) {
            fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
        } else {
            fpInput = fopen (szInputPath,"rb");
        }

        if(fpInput == NULL) {
            printf("Input file is NOT available.\n ");
            goto err;
        }

        fseek(fpInput, 0L, SEEK_END);
        if ((iInputFileDataSize = ftell(fpInput)) == -1) {
            printf("Read input file size error.\n ");
            fclose(fpInput);
            goto err;
        }
        rewind(fpInput);

        pszInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pszInputText) {
            memset(pszInputText, 0, (iInputFileDataSize+1));
            ret = fread(pszInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pszInputText fail\n");
                goto err;
            }
        } else {
            printf("Allocate pszInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("Public key file is NOT available.\n ");
            goto err;
        }

        if ((pKey = PEM_read_PUBKEY(fpPubKey, NULL, NULL, NULL)) == NULL) {
            printf("Error reading public key.\n");
            goto err;
        }


        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"rb");
        } else {
            fpSign = fopen (szSignaturePath,"rb");
        }

        if(fpSign == NULL) {
            printf("Signature file is NOT available.\n ");
            goto err;
        }

        fseek(fpSign, 0L, SEEK_END);
        if ((iSignatureFileDataSize = ftell(fpSign)) == -1) {
            printf("Read signature file size error.\n ");
            fclose(fpSign);
            goto err;
        }
        rewind(fpSign);

        pSignature = OPENSSL_malloc(sizeof(char) * (iSignatureFileDataSize+1));
        if (pSignature) {
            memset(pSignature, 0, (iSignatureFileDataSize+1));
            ret = fread(pSignature, sizeof(char), (iSignatureFileDataSize+1), fpSign);
            if (ret == 0) {
                printf("Read pSignature fail\n");
                goto err;
            }
        } else {
            printf("Allocate pSignature failed !\n");
            goto err;
        }

        dwSignatureLen = (size_t)iSignatureFileDataSize;
        fclose(fpSign);

       if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_verify_init(ctx) <= 0) {
            printf("EVP_PKEY_verify_init failed.\n");
            goto err;
        }

        ret = EVP_PKEY_verify(ctx, pSignature, dwSignatureLen, pszInputText, iInputFileDataSize);

        if(ret == 1) {
            printf("ECDSA verify PASS.\n");
        } else if(ret == 0) {
            printf("ECDSA verify FAIL.\n");
        } else if (ret < 0) {
            printf("ECDSA verify ERROR.\n");
        }
#if 0
        if(curve_type != 0) {
            printf("Error: No need to indicate curve type in ALL EDDSA mode.\n");
            goto err;
        }

        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
        if (!pctx) {
            printf("EVP_PKEY_CTX_new_id fail\n");
        }

        // Do keygen
        if(EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("EVP_PKEY_keygen_init failed.\n");
            goto err;
        }

        if(EVP_PKEY_keygen(pctx, &pKey) <= 0) {
            printf("EVP_PKEY_keygen failed.\n");
            goto err;
        } else {
            printf("Private key blob and public key generate successfully.\n");
        }

        if((ctx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign_init(ctx) <= 0) {
            printf("EVP_PKEY_sign_init failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, NULL, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("Failed to get signature length.\n");
            goto err;
        }

        if((pSignature = OPENSSL_zalloc(sig_len)) == NULL) {
            printf("OPENSSL_zalloc signature failed.\n");
            goto err;
        }

        if(EVP_PKEY_sign(ctx, pSignature, &sig_len, pszInputText, iInputFileDataSize) <= 0) {
            printf("EVP_PKEY_sign failed.\n");
            goto err;
        }

        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
        } else {
            fpSign = fopen (szSignaturePath,"wb");
        }

        fwrite(pSignature, sizeof(char), sig_len, fpSign);
        printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
        fclose(fpSign);
#endif
    }

err:
    if (szInputPath)
        free(szInputPath);          // malloc by strdup.
    if(szPublicKeyPath)
        free(szPublicKeyPath);          // malloc by strdup.
    if(szPrivateKeyPath)
        free(szPrivateKeyPath);         // malloc by strdup.
    if (szProviderPath)
        free(szProviderPath);             // malloc by strdup.
    if (szSignaturePath)
        free(szSignaturePath);             // malloc by strdup.
    if (szSharedSecretPath)
        free(szSharedSecretPath);             // malloc by strdup.
    if (szProviderName)
        free(szProviderName);

    if(pctx)
        EVP_PKEY_CTX_free(pctx);
    if(kctx)
        EVP_PKEY_CTX_free(kctx);
    if(ctx)
        EVP_PKEY_CTX_free(ctx);

    if(pSecret) {
         free(pSecret);
         pSecret = NULL;
    }

    if(pPrivkeyBlob) {
         free(pPrivkeyBlob);
         pPrivkeyBlob = NULL;
    }

    if(pszInputText) {
        free(pszInputText);
        pszInputText = NULL;
    }

    if(prov)
        OSSL_PROVIDER_unload(prov);

    return 0;
}
