/*
 *******************************************************************************
 *  Copyright (c) 2010-2025 VATICS(KNERON) Inc. All rights reserved.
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
#define OSSL_PKEY_PARAM_SM2_MODE            "SM2Mode"

#define DEFAULT_PRIVKEYBLOB_FILE_NAME	        "sm2_private_keyblob.txt"
#define DEFAULT_PUBKEY_FILE_NAME	            "sm2_public_key.pem"
#define DEFAULT_INPUT_FILE_NAME	            "sm2_input.txt"
#define DEFAULT_OUTPUT_FILE_NAME	            "sm2_output.txt"
#define DEFAULT_SHARED_SECRET_FILE_NAME        "sm2_sharedsecret.txt"
#define DEFAULT_SIGNATURE_FILE_NAME            "sm2_signature.txt"

#define MODE_SM2_KEYGEN_FOR_SM2ENC_1          1
#define MODE_SM2_KEYGEN_FOR_SM2KEX_2          2
#define MODE_SM2_KEYGEN_FOR_SM2DSA_3          3
#define MODE_SM2ENC_4                         4
#define MODE_SM2KEX_GENERATE_SHARE_SECRET_5   5
#define MODE_SM2DSA_SIGN_NOHASH_6             6
#define MODE_SM2DSA_SIGN_HASH_7               7
#define MODE_SM2DSA_VERIFY_NOHASH_8           8
#define MODE_SM2DSA_VERIFY_HASH_9             9

static void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m 1. Generate SM2 private/public key for SM2enc and write into files.\n");
    //printf("   2. Generate SM2 private/public key for SM2kex and write into files.\n");
    printf("   3. Generate SM2 private/public key for SM2dsa and write into files.\n");
    printf("   4. Read private/public key from files and do SM2enc (-i, -o and -d are available in this mode).\n");
//    printf("   5. Read a pair private/public key and one peer public key from files and do SM2kex , then write shared secret into file.\n");
    printf("   6. Read input file and private key blob from files and do SM2dsa sign with no-hashed input data and save signature.\n");
    printf("   8. Read input file and public key from files and do SM2dsa verification with no-hashed input data.\n");
    printf("-d 1: Do SM2 encryption  0:Do SM2 decryption (only available in mode 4) \n");
    printf("-k private_key_file (Using default path if not setting)\n");
    printf("-K public_key_file (Using default path if not setting)\n");
//    printf("-x shared secret file (Using default path if not setting; only available in mode 6)\n");
    printf("-s signature file (Using default path if not setting; only available in mode 6, 8)\n");
    printf("-i Input file (Using default path if NOT setting; available in mode 4, 6, 8) \n");
    printf("-o Output file (only available in mode 4)\n");
    printf("-e provider_library_path \n");
    printf("-n provider_name \n");
    printf("-h help \n");
}

/* Discard const qualifier from pointer */
static inline void *sfzutf_discard_const(const void * Ptr_p)
{
    union
    {
        const void * c_p;
        void * n_p;
    } Conversion;

    Conversion.c_p = Ptr_p;
    return Conversion.n_p;
}

int main(int argc, char** argv) 
{
    EVP_PKEY_CTX *pCtx = NULL, *pGenCtx = NULL;
    EVP_PKEY *pKey = NULL, *pPeerKey = NULL;
    unsigned char *pszInputText = NULL, *pszOutputText = NULL;
    char *szProviderPath = NULL, *szProviderName = NULL;
    char *szInputPath = NULL, *szOutputPath = NULL;
    char *szPublicKeyPath = NULL, *szPrivateKeyPath = NULL;
    size_t dwOutputTextSize = 0;
    size_t dwSecretLen = 0, dwSignLen = 0;
    unsigned char *pSecret = NULL, *pSignature = NULL;
    char *szSignaturePath = NULL, *szSharedSecretPath = NULL;
    BIGNUM *pBNPrivateKey = NULL;
    unsigned int dwPrivateKeyBlobSize = 0;
    unsigned char *pPrivkeyBlob = NULL;
    FILE *fpInput = NULL, *fpOut = NULL, *fpPrivKey = NULL, *fpPubKey = NULL, *fpShareSecret = NULL, *fpSign = NULL;
    OSSL_LIB_CTX *libctx = NULL;
    OSSL_PROVIDER *prov = NULL;
    int iInputFileDataSize = 0;
    int iEncrypt = 1;
    int ret = 0;
    int ch = -1;
    int mode = 0;

    while ((ch = getopt(argc, argv, "m:d:i:o:k:K:x:s:e:n:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 'd':
                iEncrypt = atoi(optarg);
                break;
            case 'i':
                szInputPath = strdup(optarg);
                break;
            case 'o':
                szOutputPath = strdup(optarg);
                break;                
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
                break;
//            case 'x':
//                szSharedSecretPath = strdup(optarg);
//                break;
            case 's':
                szSignaturePath = strdup(optarg);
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

    if(mode == MODE_SM2_KEYGEN_FOR_SM2ENC_1 || mode == MODE_SM2_KEYGEN_FOR_SM2KEX_2 || mode == MODE_SM2_KEYGEN_FOR_SM2DSA_3) {

        int dwSm2Mode = (mode == MODE_SM2_KEYGEN_FOR_SM2ENC_1)?1:(mode == MODE_SM2_KEYGEN_FOR_SM2KEX_2)?2:(mode == MODE_SM2_KEYGEN_FOR_SM2DSA_3)?3:0;
        OSSL_PARAM params_sm2mode[2];

        pCtx = EVP_PKEY_CTX_new_id(EVP_PKEY_SM2, NULL);
        if (!pCtx) {
            printf("EVP_PKEY_CTX_new_id fail\n");
        }

        if(!EVP_PKEY_keygen_init(pCtx)) {
            printf("EVP_PKEY_keygen_init fail\n");
        };

        params_sm2mode[0] = OSSL_PARAM_construct_int(OSSL_PKEY_PARAM_SM2_MODE, &dwSm2Mode);
        params_sm2mode[1] = OSSL_PARAM_construct_end();
        if(!EVP_PKEY_CTX_set_params(pCtx, params_sm2mode)){
            printf("EVP_PKEY_CTX_set_params error!\n");
        }

        if (EVP_PKEY_keygen(pCtx, &pKey) <= 0){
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
            fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(pPrivkeyBlob, sizeof(char), dwPrivateKeyBlobSize, fpPrivKey);
        if(mode == MODE_SM2_KEYGEN_FOR_SM2ENC_1) {
            printf("SM2 Private key blob for encryption/decryption has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        } else if(mode == MODE_SM2_KEYGEN_FOR_SM2KEX_2) {
            printf("SM2 Private key blob for key exchange has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        } else if(mode == MODE_SM2_KEYGEN_FOR_SM2DSA_3) {
            printf("SM2 Private key blob for sign/verify has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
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
            if(mode == MODE_SM2_KEYGEN_FOR_SM2ENC_1) {
                printf("SM2 public key for encryption/decryption has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
            } else if(mode == MODE_SM2_KEYGEN_FOR_SM2KEX_2) {
                printf("SM2 public key for key exchange has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
            } else if(mode == MODE_SM2_KEYGEN_FOR_SM2DSA_3) {
                printf("SM2 public key for sign/verify has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
            }
        }

        fclose(fpPubKey);
    }

    if(mode == MODE_SM2ENC_4) {

        pCtx = EVP_PKEY_CTX_new_id(EVP_PKEY_SM2, NULL);
        if (!pCtx) {
            printf("EVP_PKEY_CTX_new_id fail.\n");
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

        if(iEncrypt == 1) {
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

            if((pGenCtx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
                printf("EVP_PKEY_CTX_new failed.\n");
                goto err;
            }
 
            if(EVP_PKEY_encrypt_init(pGenCtx) <= 0) {
                printf("EVP_PKEY_encrypt_init failed.\n");
                goto err;
            }

            if(EVP_PKEY_encrypt(pGenCtx, NULL, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_encrypt get output size failed.\n");
                goto err;
            }

            pszOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

            if(EVP_PKEY_encrypt(pGenCtx, pszOutputText, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_encrypt failed.\n");
                goto err;
            }

            // Write generated cipher text into file.
            if(szOutputPath == NULL) {
                fpOut = fopen (DEFAULT_OUTPUT_FILE_NAME,"wb");
            } else {
                fpOut = fopen (szOutputPath,"wb");
            }
            fwrite(pszOutputText, sizeof(char), dwOutputTextSize, fpOut);
            printf("SM2 encrypted data has been save to %s.\n", (szOutputPath!=NULL)?szOutputPath:DEFAULT_OUTPUT_FILE_NAME);
            fclose(fpOut);
        } else {
            // Do decryption
            int iPrivateBlobFileSize = 0;

            if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"rb");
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

            if(EVP_PKEY_fromdata_init(pCtx) <= 0) {
                printf("EVP_PKEY_fromdata_init failed.\n");
                goto err;
            }

            OSSL_PARAM params[2];
            params[0] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
            params[1] = OSSL_PARAM_construct_end();

            if(EVP_PKEY_fromdata(pCtx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
                printf("EVP_PKEY_fromdata failed.\n");
                goto err;
            }

            if((pGenCtx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
                printf("EVP_PKEY_CTX_new failed.\n");
                goto err;
            }
            
            if(EVP_PKEY_decrypt_init(pGenCtx) <= 0) {
                printf("EVP_PKEY_decrypt_init failed.\n");
                goto err;
            }

            if(EVP_PKEY_decrypt(pGenCtx, pszOutputText, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_dncrypt failed.\n");
                goto err;
            }

            pszOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

            if(EVP_PKEY_decrypt(pGenCtx, pszOutputText, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_dncrypt failed.\n");
                goto err;
            }

            // Write generated cipher text into file.
            if(szOutputPath == NULL) {
                fpOut = fopen (DEFAULT_OUTPUT_FILE_NAME,"wb");
            } else {
                fpOut = fopen (szOutputPath,"wb");
            }
            fwrite(pszOutputText, sizeof(char), dwOutputTextSize, fpOut);
            printf("SM2 decrypted data has been save to %s.\n", (szOutputPath!=NULL)?szOutputPath:DEFAULT_OUTPUT_FILE_NAME);
            fclose(fpOut);
        }
    }

    if(mode == MODE_SM2KEX_GENERATE_SHARE_SECRET_5) {
        int iPrivateBlobFileSize = 0;

        pCtx = EVP_PKEY_CTX_new_id(EVP_PKEY_SM2, NULL);
        if (!pCtx) {
            printf("EVP_PKEY_CTX_new_id fail.\n");
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"rb");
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

        if(EVP_PKEY_fromdata_init(pCtx) <= 0) {
            printf("EVP_PKEY_fromdata_init failed.\n");
            goto err;
        }

        OSSL_PARAM params[2];
        params[0] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
        params[1] = OSSL_PARAM_construct_end();

        if(EVP_PKEY_fromdata(pCtx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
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

        if((pGenCtx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if (EVP_PKEY_derive_init(pGenCtx) != 1) {
            printf("EVP_PKEY_derive_init error.\n");
            goto err;
        }

        if (EVP_PKEY_derive_set_peer(pGenCtx, pPeerKey) != 1) {
            printf("EVP_PKEY_derive_set_peer error. \n");
            goto err;
        }

        if (EVP_PKEY_derive(pGenCtx, NULL, &dwSecretLen) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(dwSecretLen > 0) {
            pSecret = (unsigned char*)calloc(1, dwSecretLen);
        }

        if(pSecret == NULL) {
            printf("Allocate pSecret failed.\n");
            goto err;
        }

        if (EVP_PKEY_derive(pGenCtx, pSecret, &dwSecretLen) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(szSharedSecretPath == NULL) {
            fpShareSecret = fopen (DEFAULT_SHARED_SECRET_FILE_NAME,"wb");
        } else {
            fpShareSecret = fopen (szSharedSecretPath,"wb");
        }

        fwrite(pSecret, sizeof(char), dwSecretLen, fpShareSecret);
        printf("shared secret has been save to %s.\n", (szSharedSecretPath!=NULL)?szSharedSecretPath:DEFAULT_SHARED_SECRET_FILE_NAME);
        fclose(fpShareSecret);
    }

    if ((mode == MODE_SM2DSA_SIGN_NOHASH_6) || (mode == MODE_SM2DSA_SIGN_HASH_7)) {
        int iPrivateBlobFileSize = 0;
        pCtx = EVP_PKEY_CTX_new_id(EVP_PKEY_SM2, NULL);
        if (!pCtx) {
            printf("EVP_PKEY_CTX_new_id fail.\n");
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"rb");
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

        if(EVP_PKEY_fromdata_init(pCtx) <= 0) {
            printf("EVP_PKEY_fromdata_init failed.\n");
            goto err;
        }

        OSSL_PARAM params[2];
        params[0] = OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PRIV_KEY, (void*)pPrivkeyBlob, iPrivateBlobFileSize);
        params[1] = OSSL_PARAM_construct_end();

        if(EVP_PKEY_fromdata(pCtx, &pKey, EVP_PKEY_KEYPAIR, params) <= 0) {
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

        if((pGenCtx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(mode == MODE_SM2DSA_SIGN_NOHASH_6) {
            if(EVP_PKEY_sign_init(pGenCtx) <= 0) {
                printf("EVP_PKEY_sign_init failed.\n");
                goto err;
            }

            if(EVP_PKEY_sign(pGenCtx, NULL, &dwSignLen, pszInputText, iInputFileDataSize) <= 0) {
                printf("Failed to get signature length.\n");
                goto err;
            }

            if((pSignature = OPENSSL_zalloc(dwSignLen)) == NULL) {
                printf("OPENSSL_zalloc signature failed.\n");
                goto err;
            }

            if(EVP_PKEY_sign(pGenCtx, pSignature, &dwSignLen, pszInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_sign failed.\n");
                goto err;
            }

            if(szSignaturePath == NULL) {
                fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
            } else {
                fpSign = fopen (szSignaturePath,"wb");
            }

            fwrite(pSignature, sizeof(char), dwSignLen, fpSign);
            printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
            fclose(fpSign);
        } else {
            //mode == MODE_SM2DSA_SIGN_HASH
        }
    }

    if ((mode == MODE_SM2DSA_VERIFY_NOHASH_8) || (mode == MODE_SM2DSA_VERIFY_HASH_9)) {
        int iSignatureFileDataSize = 0;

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

        dwSignLen = (size_t)iSignatureFileDataSize;
        fclose(fpSign);

        if((pCtx = EVP_PKEY_CTX_new(pKey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new failed.\n");
            goto err;
        }

        if(EVP_PKEY_verify_init(pCtx) <= 0) {
            printf("EVP_PKEY_verify_init failed.\n");
            goto err;
        }

        ret = EVP_PKEY_verify(pCtx, pSignature, dwSignLen, pszInputText, iInputFileDataSize);

        if(ret == 1) {
            printf("SM2 verify PASS.\n");
        } else if(ret == 0) {
            printf("SM2 verify FAIL.\n");
        } else if (ret < 0) {
            printf("SM2 verify ERROR.\n");
        }
    }
err:
    if (szInputPath)
        free(szInputPath);          // malloc by strdup.
    if (szOutputPath)
        free(szOutputPath);
    if (szPublicKeyPath)
        free(szPublicKeyPath);          // malloc by strdup.
    if (szPrivateKeyPath)
        free(szPrivateKeyPath);         // malloc by strdup.
    if (szProviderPath)
        free(szProviderPath);             // malloc by strdup.
    if (szSignaturePath)
        free(szSignaturePath);             // malloc by strdup.
    if (szSharedSecretPath)
        free(szSharedSecretPath);             // malloc by strdup.
    if (szProviderName)
        free(szProviderName);

    if(pSecret)
        free(pSecret);

    if(pSignature)
        free(pSignature);

    if(pszInputText) {
        free(pszInputText);
        pszInputText = NULL;
    }

    if(pszOutputText) {
        free(pszOutputText);
        pszOutputText = NULL;
    }

    if(pBNPrivateKey)
        BN_free(pBNPrivateKey);

    if(pCtx)
        EVP_PKEY_CTX_free(pCtx);

    if(pGenCtx)
        EVP_PKEY_CTX_free(pGenCtx);

    if(prov)
        OSSL_PROVIDER_unload(prov);

    return 0;
}
