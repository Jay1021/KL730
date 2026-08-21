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

#include <openssl/bn.h>
#include <openssl/ec.h>
#include <openssl/engine.h>

#define PRIVKEY_FILE_NAME	            "ecdsa_private_key.txt"
#define PRIVKEYBLOB_FILE_NAME	        "ecdsa_private_keyblob.txt"
#define PUBKEY_FILE_NAME	            "ecdsa_public_key.txt"
#define DEFAULT_INPUT_FILE_NAME	    "ecdsa_input.txt"
#define DEFAULT_SIGNATURE_FILE_NAME    "ecdsa_signature.txt"
#define DEFAULT_SHARED_SECRET_FILE_NAME	"ecdh_sharedsecret.txt"

#define MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1          1
#define MODE_ECDSA_DEBUG_MODE_KEYGEN_2                 2
#define MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_3            3
#define MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_RAW_4        4
#define MODE_ECDH_COMPARE_SHARE_SECRET_5               5
#define MODE_ECDH_GENERATE_SHARE_SECRET_6              6
#define MODE_ECDSA_KEYGEN_7                            7
#define MODE_ECDSA_DO_HASHED_SIGN_8                    8
#define MODE_ECDSA_DO_NONHASHED_SIGN_9                 9
#define MODE_ECDSA_DO_HASHED_VERIFY_10                10
#define MODE_ECDSA_DO_NONHASHED_VERIFY_11             11

struct ec_supported_list {
    int nid;
    const char *comment;
} EC_SUPPORTED_LIST;

static void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m \n");
    printf("      1: (Debug mode) Generate key and do sign and verify simultaneously. \n");
    printf("      2: (Debug mode) Only generate private_key_blob/public_key and save into correspond files.\n");
    printf("      3: (Debug mode) Read private_key_blob/public_key from correspond files and do sign and verify.\n");
    printf("      4: (Debug mode) Read private_key/public_key from correspond files and do sign and verify.\n");
    printf("      5: (Debug mode) Generated two key pairs ec_key and do ECDH key exchange to generate shared secret.\n");
    printf("      6: Read ECDH private key blob and public PEER key, then generate shared secret and save to correspond file.\n");
    printf("      7: Generate ECDSA/ECDH private_key_blob/public_key(PEM) and save to correspond files.\n");
    printf("      8: Read input file and private key blob, then do sign with hash and save signature into correspond file.\n");
    printf("      9: Read input file and private key blob, then do sign without hash and save signature into correspond file.\n");
    printf("     10: Read input file, public key(PEM) and generated signature file with hash, then do verification.\n");
    printf("     11: Read input file, public key(PEM) and generated signature file without hash, then do verification.\n");
    printf("-c (select curve type) 3:SECP160r1, 4:NIST_SECP192, 5:NIST_SECP224, 6:NIST_SECP256, 7:NIST_SECP384, 8:NIST_SECP521 \n");
    printf("-d (0:Generate ECDSA key 1:Generate ECDH key)(only for mode 7) -i plain_text_file -k private_key_file or private_keyblob_file -K public_key_file \n");
    printf("-s signature_file -x shared_secret_file(only for mode 6) -e engine.so_path\n");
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

static const char* find_comment_from_ec_list(int NID, EC_builtin_curve *curves, size_t len)
{
    (void)NID;
    unsigned int i = 0;
    while(i<len) {
        //printf("curves[%d].nid = %d, curves[%d].comment = %s\n", i,i,curves[i].nid, curves[i].comment);
        if(curves[i].nid == NID)
            return curves[i].comment;
        i++;
    }
    return NULL;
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
    EC_KEY *eckey = NULL, *ecPeerKey = NULL;
    EVP_PKEY *pKey = NULL;
    unsigned char tbs[128] = "EC Test sample";
    unsigned char *pszInputText = NULL;
    unsigned char *pSecret = NULL;
    size_t secret_len = 0;
    int nid = 0, ret = 0;
    int mode = 0, isEcdh = 0;
    FILE *fp = NULL, *fpInput = NULL, *fpSign = NULL, *fpShareSecret = NULL;
    FILE *fpPrivKey = NULL, *fpPubKey = NULL;
    int curve_type = 0;
    int iInputFileDataSize = 0;

    int ch = -1;
    ENGINE* e = NULL;
    char *szEnginePath = NULL, *szInputPath = NULL, *szPublicKeyPath = NULL, *szPrivateKeyPath = NULL, *szSignaturePath = NULL, *szSharedSecretPath = NULL;
    char *privkey = NULL, *privkeyblob = NULL, *pubkey = NULL;
    unsigned char *pPrivkeyBlob = NULL;
    unsigned char *pSignature = NULL;
    EC_builtin_curve *curves = NULL;
    size_t crv_len = 0, buf_len = 0;
    unsigned int dwSignatureLen = 0;

    const BIGNUM *pBNPrivateKey = NULL;
    BIGNUM *pBNPrivKey = NULL;
    const EC_POINT *pECPublicKey = NULL;
    BN_CTX *ctx = BN_CTX_new();

    while ((ch = getopt(argc, argv, "m:i:d:k:K:c:s:x:e:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 'i':
                szInputPath = strdup(optarg);
                break;
            case 'd':
                isEcdh = atoi(optarg);
                break;
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
                break;
            case 'c':
                curve_type = atoi(optarg);
                break;
            case 's':
                szSignaturePath = strdup(optarg);
                break;
            case 'x':
                szSharedSecretPath = strdup(optarg);
                break;
            case 'e':
                szEnginePath = strdup(optarg);
                break;
            case 'h':
            default:
                help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (szEnginePath != NULL) {
        //==== Adding the following to use the SecretSkin engine ====
        ENGINE_load_dynamic();
        if ((e=ENGINE_by_id("dynamic")) == NULL) {
            fprintf(stderr, "Error finding specified ENGINE\n");
            exit(EXIT_FAILURE);
        } else {
            if (!ENGINE_ctrl_cmd_string(e, "SO_PATH", szEnginePath, 0) ||
                !ENGINE_ctrl_cmd_string(e, "LOAD", NULL, 0)) {
                fprintf(stderr, "Error dynamic loading SecretSkin ENGINE\n");
                ENGINE_free(e);
                e = NULL;
                exit(EXIT_FAILURE);
            } else if (!ENGINE_set_default(e, ENGINE_METHOD_ALL)) {
                fprintf(stderr, "Error using ENGINE\n");
                exit(EXIT_FAILURE);
            }
            ENGINE_free(e); // for ENGINE_by_id
        }
        //=======================================================
    }

    if(mode < MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1 || mode > MODE_ECDSA_DO_NONHASHED_VERIFY_11) {
        printf("Mode setting error. Must be 1~11.\n");
        exit(EXIT_FAILURE);
    }

    if(mode >= MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1 && mode <= MODE_ECDSA_DO_NONHASHED_SIGN_9) {
        crv_len = EC_get_builtin_curves(NULL, 0);
        curves = OPENSSL_malloc(sizeof(*curves) * crv_len);
        if(curves == NULL) {
            printf("Allocate curves failed.\n");
            goto err;
        }
        EC_get_builtin_curves(curves, crv_len);

        if((nid = curve_type_to_NID(curve_type)) < 0) {
            printf("Curve NID set error.\n");
            goto err;
        } else {
            const char* n = find_comment_from_ec_list(nid, curves, crv_len);
            if(n != NULL) {
                printf("Using curve : %s \n", n);
            } else {
                printf("Cannot find corresponded curve type.\n");
                goto err;
            }
        }

        if((eckey = EC_KEY_new_by_curve_name(nid)) == NULL) {
            printf("EC_KEY_new_by_curve_name ERROR.\n");
            goto err;
        }
    }

    if(mode >= MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1 && mode <= MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_RAW_4)
    {
        if(mode == MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1 || mode == MODE_ECDSA_DEBUG_MODE_KEYGEN_2) {
            // Generate random private/public key pair.
            if(EC_KEY_generate_key(eckey) < 1) {
                printf("EC_KEY_generate_key ERROR.\n");
                goto err;
            }

            pBNPrivateKey = EC_KEY_get0_private_key(eckey);
            privkeyblob = BN_bn2hex(pBNPrivateKey);
            printf("priv_keyblob = %s\n", privkeyblob);

            pECPublicKey = EC_KEY_get0_public_key(eckey);
            unsigned char* public_buf;
            buf_len = EC_POINT_point2buf(EC_KEY_get0_group(eckey), pECPublicKey, EC_KEY_get_conv_form(eckey), &public_buf, ctx);
            pubkey = EC_POINT_point2hex(EC_KEY_get0_group(eckey), pECPublicKey, EC_KEY_get_conv_form(eckey), ctx);
            printf("pubkey = %s\n", pubkey);
        }

        if(mode == MODE_ECDSA_DEBUG_KEYGEN_SIGN_VERIFY_1) {
            unsigned int* ptPrivKeyBlob = NULL;

            if( (ptPrivKeyBlob = (unsigned int*)EC_KEY_get_ex_data(eckey, 1) ) == NULL ) {
                printf("%s(): Invalid key with NULL Ex data!\n", __func__);
                goto err;
            }
            *ptPrivKeyBlob = 1;
        }

        if(mode == MODE_ECDSA_DEBUG_MODE_KEYGEN_2) {
            // Write generated public/private key into file.
            if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (PRIVKEYBLOB_FILE_NAME,"wb");
            } else {
                fpPrivKey = fopen (szPrivateKeyPath,"wb");
            }
            fwrite(privkeyblob, sizeof(char), BN_num_bytes(pBNPrivateKey)*2, fpPrivKey);
            fclose(fpPrivKey);

            if(szPublicKeyPath == NULL) {
                fpPubKey = fopen (PUBKEY_FILE_NAME,"wb");
            } else {
                fpPubKey = fopen (szPublicKeyPath,"wb");
            }
            fwrite(pubkey, sizeof(char), buf_len*2, fpPubKey);
            fclose(fpPubKey);

            printf("EC private_blob_key and public_key generate successfully and save to %s and %s.\n", szPrivateKeyPath?szPrivateKeyPath:PRIVKEYBLOB_FILE_NAME, szPublicKeyPath?szPublicKeyPath:PUBKEY_FILE_NAME);
            goto err;
        }

        if (mode == MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_3) {
            unsigned int* ptPrivKeyBlob = NULL;
            EC_POINT *point = EC_POINT_new(EC_KEY_get0_group(eckey));
            int iPrivateBlobFileSize = 0;
            int iPublicFileSize = 0;

            if( (ptPrivKeyBlob = (unsigned int*)EC_KEY_get_ex_data(eckey, 1) ) == NULL ) {
                printf("%s(): Invalid key with NULL Ex data!\n", __func__);
                goto err;
            }
            *ptPrivKeyBlob = 1;

            if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (PRIVKEYBLOB_FILE_NAME,"rb");
            } else {
                fpPrivKey = fopen (szPrivateKeyPath,"rb");
            }

            fseek(fpPrivKey, 0L, SEEK_END);
            if ((iPrivateBlobFileSize = ftell(fpPrivKey)) == -1) {
                printf("Read Private Key blob file size error.\n ");
                fclose(fpPrivKey);
                goto err;
            }
            rewind(fpPrivKey);

            privkeyblob = OPENSSL_malloc(sizeof(char) * (iPrivateBlobFileSize+1));
            if (privkeyblob) {
                memset(privkeyblob, 0, (iPrivateBlobFileSize+1));
                ret = fread(privkeyblob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
                if (ret == 0) {
                    printf("Read priv_keyblob fail\n");
                }
                else {
                    printf("priv_keyblob = %s\n", privkeyblob);
                }
                BN_hex2bn(sfzutf_discard_const(&pBNPrivateKey),privkeyblob);
                EC_KEY_set_private_key(eckey, pBNPrivateKey);
            }
            fclose(fpPrivKey);

            if(szPublicKeyPath == NULL) {
                fpPubKey = fopen (PUBKEY_FILE_NAME,"rb");
            } else {
                fpPubKey = fopen (szPublicKeyPath,"rb");
            }

            fseek(fpPubKey, 0L, SEEK_END);
            if ((iPublicFileSize = ftell(fpPubKey)) == -1) {
                printf("Read Public Key file size error.\n ");
                fclose(fpPubKey);
                goto err;
            }
            rewind(fpPubKey);

            pubkey = OPENSSL_malloc(sizeof(char) *(iPublicFileSize+1));
            if (pubkey) {
                memset(pubkey, 0, (iPublicFileSize+1));
                ret = fread(pubkey, (iPublicFileSize), 1, fpPubKey);
                if (ret == 0) {
                    printf("Read pub_key fail\n");
                } else if (pubkey) {
                    printf("pubkey = %s\n", pubkey);
                }
                EC_POINT_hex2point(EC_KEY_get0_group(eckey), pubkey, point, ctx);
                EC_KEY_set_public_key(eckey, point);
                EC_POINT_free(point);
            }
            fclose(fpPubKey);
        }

        if(mode == MODE_ECDSA_DEBUG_MODE_SIGN_VERIFY_RAW_4) {
            unsigned int* ptPrivKeyBlob = NULL;
            EC_POINT *point = EC_POINT_new(EC_KEY_get0_group(eckey));
            int iPrivateFileSize = 0;
            int iPublicFileSize = 0;

            if( (ptPrivKeyBlob = (unsigned int*)EC_KEY_get_ex_data(eckey, 1) ) == NULL ) {
                printf("%s(): Invalid key with NULL Ex data!\n", __func__);
                goto err;
            }
            *ptPrivKeyBlob = 0;

            if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (PRIVKEY_FILE_NAME,"rb");
            } else {
                fpPrivKey = fopen (szPrivateKeyPath,"rb");
            }

            fseek(fpPrivKey, 0L, SEEK_END);
            if ((iPrivateFileSize = ftell(fpPrivKey)) == -1) {
                printf("Read Private Key file size error.\n ");
                fclose(fpPrivKey);
                goto err;
            }
            rewind(fpPrivKey);

            privkey = OPENSSL_malloc(sizeof(char) * (iPrivateFileSize+1));
            if (privkey) {
                memset(privkey, 0, (iPrivateFileSize+1));
                ret = fread(privkey, sizeof(char), (iPrivateFileSize+1), fpPrivKey);
                if (ret == 0) {
                    printf("Read priv_key fail\n");
                }
                else {
                    printf("priv_key = %s\n", privkey);
                }
                BN_hex2bn(sfzutf_discard_const(&pBNPrivateKey),privkey);
                EC_KEY_set_private_key(eckey, pBNPrivateKey);
            }
            fclose(fpPrivKey);

            if(szPublicKeyPath == NULL) {
                fpPubKey = fopen (PUBKEY_FILE_NAME,"rb");
            } else {
                fpPubKey = fopen (szPublicKeyPath,"rb");
            }

            fseek(fpPubKey, 0L, SEEK_END);
            if ((iPublicFileSize = ftell(fpPubKey)) == -1) {
                printf("Read Public Key file size error.\n ");
                fclose(fpPubKey);
                goto err;
            }
            rewind(fpPubKey);

            pubkey = OPENSSL_malloc(sizeof(char) *(iPublicFileSize+1));
            if (pubkey) {
                memset(pubkey, 0, (iPublicFileSize+1));
                ret = fread(pubkey, (iPublicFileSize), 1, fpPubKey);
                if (ret == 0) {
                    printf("Read pub_key fail\n");
                } else if (pubkey) {
                    printf("pubkey = %s\n", pubkey);
                }
                EC_POINT_hex2point(EC_KEY_get0_group(eckey), pubkey, point, ctx);
                EC_KEY_set_public_key(eckey, point);
                EC_POINT_free(point);
            }
            fclose(fpPubKey);
        }

        dwSignatureLen = ECDSA_size(eckey);

        // Load plain text
        if((fp = fopen(szInputPath,"rb")) == NULL) {
            printf("Use the default message \"%s\"\n", tbs);
        } else {
            memset(tbs, 0, sizeof(tbs));
            ret = fread(tbs,sizeof(char),sizeof(tbs),fp);
            if (ret == 0)
                printf("Read plain text fail\n");
            else {
                if(tbs[0] == '\0') {
                    printf("Cannot read plain text .\n");
                } else {
                    printf("Use the message \"%s\" \n", tbs);
                }
            }
            fclose(fp);
        }

        if((pSignature = OPENSSL_malloc(dwSignatureLen)) == NULL)
            goto err;

        if(!ECDSA_sign(0, tbs, sizeof(tbs), pSignature, &dwSignatureLen, eckey)) {
            printf("ECDSA_sign ERROR. Maybe provided key length is less than needed.\n");
            goto err;
        }

        fpSign = fopen ("signature","wb");
        fwrite((void*)pSignature, dwSignatureLen, 1, fpSign);
        fclose(fpSign);

        ret = ECDSA_verify(0, tbs, sizeof(tbs), pSignature, dwSignatureLen, eckey);

        if(ret == 1) {
            printf("ECDSA verify PASS.\n");
        } else if(ret == 0) {
            printf("ECDSA verify FAIL.\n");
        } else if (ret < 0) {
            printf("ECDSA verify ERROR.\n");
        }
    }

    if(mode == MODE_ECDSA_KEYGEN_7) {
        unsigned int dwPrivateKeyBlobSize = 0;

        if(e) {
            unsigned int *pEcdh = NULL;
            if( (pEcdh = (unsigned int*)EC_KEY_get_ex_data(eckey, 2) ) == NULL ) {
                printf("%s(): Ex data 2 (pECDH) is NULL!\n", __func__);
                goto err;
            }

            if(isEcdh)
                *pEcdh = 1;
            else
                *pEcdh = 0;
        }

        // Generate random private/public key pair.
        if(EC_KEY_generate_key(eckey) < 1) {
            printf("EC_KEY_generate_key ERROR.\n");
            goto err;
        }

        pBNPrivateKey = EC_KEY_get0_private_key(eckey);
        dwPrivateKeyBlobSize = BN_num_bytes(pBNPrivateKey);
        pPrivkeyBlob = OPENSSL_malloc(sizeof(char) * dwPrivateKeyBlobSize);
        BN_bn2bin(pBNPrivateKey, pPrivkeyBlob);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (PRIVKEYBLOB_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(pPrivkeyBlob, sizeof(char), dwPrivateKeyBlobSize, fpPrivKey);
        printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:PRIVKEYBLOB_FILE_NAME);
        fclose(fpPrivKey);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        if(EVP_PKEY_set1_EC_KEY(pKey, eckey) < 1) {
            printf("EVP_PKEY_set1_EC_KEY failed.\n");
            goto err;
        }

        if (PEM_write_PUBKEY(fpPubKey, pKey) < 1) {
            printf("EPEM_write_PUBKEY failed.\n");
            goto err;
        }

        printf("Public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:PUBKEY_FILE_NAME);
        fclose(fpPubKey);
    }

    if((mode == MODE_ECDSA_DO_HASHED_SIGN_8) || (mode == MODE_ECDSA_DO_NONHASHED_SIGN_9)) {
        unsigned int* ptPrivKeyBlob = NULL;
        int iPrivateBlobFileSize = 0;
        pBNPrivKey = BN_new();

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (PRIVKEYBLOB_FILE_NAME,"rb");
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

        pPrivkeyBlob = OPENSSL_malloc(sizeof(char) * (iPrivateBlobFileSize+1));

        if(!pPrivkeyBlob) {
            goto err;
        }

        memset(pPrivkeyBlob, 0, (iPrivateBlobFileSize+1));
        ret = fread(pPrivkeyBlob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
        if (ret == 0) {
            printf("Read priv_keyblob fail\n");
        }

        BN_bin2bn(pPrivkeyBlob, iPrivateBlobFileSize, pBNPrivKey);
        EC_KEY_set_private_key(eckey, pBNPrivKey);
        fclose(fpPrivKey);

        if( (ptPrivKeyBlob = (unsigned int*)EC_KEY_get_ex_data(eckey, 1) ) == NULL ) {
            printf("%s(): Invalid key with NULL Ex data!\n", __func__);
            goto err;
        }
        *ptPrivKeyBlob = 1;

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

        if(mode == MODE_ECDSA_DO_HASHED_SIGN_8) {
            dwSignatureLen = ECDSA_size(eckey);

            if((pSignature = OPENSSL_zalloc(dwSignatureLen)) == NULL)
                goto err;

            if(!ECDSA_sign(NID_sha256, pszInputText, iInputFileDataSize, pSignature, &dwSignatureLen, eckey)) {
                printf("ECDSA_sign ERROR. Maybe provided key length is less than needed.\n");
                goto err;
            }
        } else if (mode == MODE_ECDSA_DO_NONHASHED_SIGN_9) {
            ECDSA_SIG *ecdsa_sig = NULL;

            ecdsa_sig = ECDSA_do_sign(pszInputText, iInputFileDataSize, eckey);

            dwSignatureLen = i2d_ECDSA_SIG(ecdsa_sig, &pSignature);
        } else {
            printf("In signature mode but mode is incorrect. Should not show this message.\n");
            goto err;
        }

        if(szSignaturePath == NULL) {
            fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
        } else {
            fpSign = fopen (szSignaturePath,"wb");
        }

        fwrite(pSignature, sizeof(char), dwSignatureLen, fpSign);
        printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
        fclose(fpSign);
    }

    if((mode == MODE_ECDSA_DO_HASHED_VERIFY_10) || (mode == MODE_ECDSA_DO_NONHASHED_VERIFY_11)) {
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
            fpPubKey = fopen (PUBKEY_FILE_NAME,"rb");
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

        if((eckey = (EC_KEY*)EVP_PKEY_get1_EC_KEY(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        fclose(fpPubKey);

        {
            int iSignatureFileDataSize = 0;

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

            dwSignatureLen = (unsigned int)iSignatureFileDataSize;
            fclose(fpSign);
        }

        if(mode == MODE_ECDSA_DO_HASHED_VERIFY_10) {
            ret = ECDSA_verify(NID_sha256, pszInputText, iInputFileDataSize, pSignature, dwSignatureLen, eckey);
        } else if (mode == MODE_ECDSA_DO_NONHASHED_VERIFY_11) {
            // Note : Bacause after the function call of d2i_ECDSA_SIG, the address of pSignature will be changed.
            //           Thus, the freeing issue will occur when we free pSignature at the end of use.
            //           So we need to allocate a new pointer point to the address of pSignature and pass it into d2i_ECDSA_SIG,
            //           the address of pSignature will not be changed and the freeing issue will not occur.
            unsigned char *pSignatureUsedFor_d2i_ECDSA_SIG = pSignature;

            ECDSA_SIG *ecdsa_sig = d2i_ECDSA_SIG(NULL, (const unsigned char**)&pSignatureUsedFor_d2i_ECDSA_SIG, dwSignatureLen);

            ret = ECDSA_do_verify(pszInputText, iInputFileDataSize, ecdsa_sig, eckey);
        } else {
            printf("In Verify mode but mode is incorrect. Should not show this message.\n");
            goto err;
        }

        if(ret == 1) {
            printf("ECDSA verify PASS.\n");
        } else if(ret == 0) {
            printf("ECDSA verify FAIL.\n");
        } else if (ret < 0) {
            printf("ECDSA verify ERROR.\n");
        }
    }

    if(mode == MODE_ECDH_COMPARE_SHARE_SECRET_5) {
        // In EIP-130, the function of Genkey between ECDH and ECDSA cannot be shared. Must using ex data (index=2) to indicate it.
        // 0 : Want to generate ECDSA key pair
        // 1 : Want to generate ECDH key pair
        if(e) {
            unsigned int *pEcdh = NULL;
            if( (pEcdh = (unsigned int*)EC_KEY_get_ex_data(eckey, 2) ) == NULL ) {
                printf("%s(): Ex data 2 (pECDH) is NULL!\n", __func__);
                goto err;
            }
            *pEcdh = 1;
        }
        // Generate random private/public key pair.
        if(EC_KEY_generate_key(eckey) < 1) {
            printf("EC_KEY_generate_key ERROR.\n");
            goto err;
        }

        if((ecPeerKey = EC_KEY_new_by_curve_name(nid)) == NULL) {
            printf("EC_KEY_new_by_curve_name ERROR.\n");
            goto err;
        }

        // In EIP-130, the function of Genkey between ECDH and ECDSA cannot be shared. Must using ex data (index=2) to indicate it.
        // 0 : Want to generate ECDSA key pair
        // 1 : Want to generate ECDH key pair
        if(e) {
            unsigned int *pEcdh = NULL;
            if( (pEcdh = (unsigned int*)EC_KEY_get_ex_data(ecPeerKey, 2) ) == NULL ) {
                printf("%s(): Ex data 2 (pECDH) is NULL!\n", __func__);
                goto err;
            }
            *pEcdh = 1;
        }

        if(EC_KEY_generate_key(ecPeerKey) < 1) {
            printf("EC_KEY_generate_key ERROR.\n");
            goto err;
        }

        secret_len = (EC_GROUP_get_degree(EC_KEY_get0_group(eckey))+7)/8;

        if(secret_len > 0) {
            pSecret = OPENSSL_malloc(secret_len);
        }

        if(pSecret == NULL) {
            printf("OPENSSL_malloc allocate failed.\n");
            goto err;
        }

        secret_len = ECDH_compute_key(pSecret, secret_len, EC_KEY_get0_public_key(ecPeerKey), eckey, NULL);

        unsigned char *pSecret2 = NULL;
        size_t secret_len_2 = (EC_GROUP_get_degree(EC_KEY_get0_group(eckey))+7)/8;
        if(secret_len_2 > 0) {
            pSecret2 = OPENSSL_malloc(secret_len_2);
        }

        secret_len_2 = ECDH_compute_key(pSecret2, secret_len_2, EC_KEY_get0_public_key(eckey), ecPeerKey, NULL);

        if(!memcmp(pSecret, pSecret2,  secret_len)) {
            printf("Gererate ECDH shared secret success!\n");
        } else {
            printf("Gererate ECDH shared secret failed!\n");
        }
    }

    if(mode == MODE_ECDH_GENERATE_SHARE_SECRET_6) {
        int iPrivateBlobFileSize = 0;
        pBNPrivKey = BN_new();
        // In EIP-130, the function of Genkey between ECDH and ECDSA cannot be shared. Must using ex data (index=2) to indicate it.
        // 0 : Want to generate ECDSA key pair
        // 1 : Want to generate ECDH key pair
        if(e) {
            unsigned int *pEcdh = NULL;
            if( (pEcdh = (unsigned int*)EC_KEY_get_ex_data(eckey, 2) ) == NULL ) {
                printf("%s(): Ex data 2 (pECDH) is NULL!\n", __func__);
                goto err;
            }
            *pEcdh = 1;
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (PRIVKEYBLOB_FILE_NAME,"rb");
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

        pPrivkeyBlob = OPENSSL_malloc(sizeof(char) * (iPrivateBlobFileSize+1));

        if(!pPrivkeyBlob) {
            goto err;
        }

        memset(pPrivkeyBlob, 0, (iPrivateBlobFileSize+1));
        ret = fread(pPrivkeyBlob, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
        if (ret == 0) {
            printf("Read priv_keyblob fail\n");
        }

        BN_bin2bn(pPrivkeyBlob, iPrivateBlobFileSize, pBNPrivKey);
        EC_KEY_set_private_key(eckey, pBNPrivKey);

        fclose(fpPrivKey);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (PUBKEY_FILE_NAME,"rb");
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

        if((ecPeerKey = (EC_KEY*)EVP_PKEY_get1_EC_KEY(pKey)) == NULL) {
            printf("%s(): Getting RSA key from EVP_PKEY failed!\n", __func__);
            return 0;
        }

        secret_len = (EC_GROUP_get_degree(EC_KEY_get0_group(eckey))+7)/8;

        if(secret_len > 0) {
            pSecret = OPENSSL_malloc(secret_len);
        }

        if(pSecret == NULL) {
            printf("OPENSSL_malloc allocate failed.\n");
            goto err;
        }

        secret_len = ECDH_compute_key(pSecret, secret_len, EC_KEY_get0_public_key(ecPeerKey), eckey, NULL);

        if(szSharedSecretPath == NULL) {
            fpShareSecret = fopen (DEFAULT_SHARED_SECRET_FILE_NAME,"wb");
        } else {
            fpShareSecret = fopen (szSharedSecretPath,"wb");
        }

        fwrite(pSecret, sizeof(char), secret_len, fpShareSecret);
        printf("shared secret has been save to %s.\n", (szSharedSecretPath!=NULL)?szSharedSecretPath:DEFAULT_SHARED_SECRET_FILE_NAME);
        fclose(fpShareSecret);
    }

err:

    if (szInputPath)
        free(szInputPath);          // malloc by strdup. 
    if(szPublicKeyPath)
        free(szPublicKeyPath);          // malloc by strdup.
    if(szPrivateKeyPath)
        free(szPrivateKeyPath);         // malloc by strdup. 
    if (szEnginePath) 
        free(szEnginePath);             // malloc by strdup. 

    if(privkey)
        OPENSSL_free(privkey);
    if(privkeyblob)
        OPENSSL_free(privkeyblob);
    if(pPrivkeyBlob)
        OPENSSL_free(pPrivkeyBlob);
    if(pubkey)
        OPENSSL_free(pubkey);
    if(pSignature)
        OPENSSL_free(pSignature);
    if(pSecret)
        OPENSSL_free(pSecret);
    if(pBNPrivKey)
        BN_free(pBNPrivKey);

    BN_CTX_free(ctx);

    if(pBNPrivKey)
        BN_free(pBNPrivKey);

    BN_CTX_free(ctx);

    EC_KEY_free(eckey);

    EVP_PKEY_free(pKey);

    return 0;
}
