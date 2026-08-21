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
#include <openssl/evp.h>
#include <openssl/engine.h>

#define DEFAULT_PRIVKEY_FILE_NAME	"sm2_private_key.txt"
#define DEFAULT_PRIVKEYBLOB_FILE_NAME	"sm2_private_keyblob.txt"
#define DEFAULT_PUBKEY_FILE_NAME	"sm2_public_key.txt"
#define DEFAULT_PRIVKEYBLOB_FILE_NAME_2	"sm2_private_keyblob2.txt"
#define DEFAULT_PUBKEY_FILE_NAME_2  "sm2_public_key2.txt"
#define DEFAULT_INPUT_FILE_NAME	"sm2_input.txt"
#define DEFAULT_OUTPUT_FILE_NAME	"sm2_output.txt"
#define DEFAULT_SHARED_SECRET_FILE_NAME	"sm2_sharedsecret.txt"
#define DEFAULT_SIGNATURE_FILE_NAME	"sm2_signature.txt"

#define MODE_SM2_KEYGEN_FOR_SM2ENC          1
#define MODE_SM2_KEYGEN_FOR_SM2KEX          2
#define MODE_SM2_KEYGEN_FOR_SM2DSA          3
#define MODE_SM2ENC                         4
#define MODE_SM2KEX_COMPARE_SHARE_SECRET    5
#define MODE_SM2KEX_GENERATE_SHARE_SECRET   6
#define MODE_SM2DSA_SIGN_NOHASH             7
#define MODE_SM2DSA_SIGN_HASH               8

static void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m 1. Generate SM2 private/public key for SM2enc and write into files.\n");
    printf("   2. Generate SM2 private/public key for SM2kex and write into files.\n");
    printf("   3. Generate SM2 private/public key for SM2dsa and write into files.\n");
    printf("   4. Read private/public key from files and do SM2enc (-i, -o and -d are available in this mode).\n");
    printf("   5. Read two pair private/public key from files and do SM2kex and compare shared secret (-y and -Y are available in this mode).\n");
    printf("   6. Read a pair private/public key and one peer public key from files and do SM2kex , then write shared secret into file. (-Y is available in this mode).\n");
    printf("   7. Read private/public key from files and do SM2dsa with no-hashed input data. (-D is available in this mode).\n");
    printf("   8. Read private/public key from files and do SM2dsa with hashed input data. (-D is available in this mode).\n");
    printf("-d 1: Do SM2 encryption  0:Do SM2 decryption (only available in mode 4) \n");
    printf("-D 1: Do SM2 signature  0:Do SM2 verify (only available in mode 7, 8) \n");
    printf("-k private_key_file (Using default path if not setting)\n");
    printf("-K public_key_file (Using default path if not setting)\n");
    printf("-y Secondary private_key_file (Using default path if not setting; only available in mode 5)\n");
    printf("-Y Secondary public_key_file (Using default path if not setting; only available in mode 5, 6)\n");
    printf("-x shared secret file (Using default path if not setting; only available in mode 6)\n");
    printf("-s signature file (Using default path if not setting; only available in mode 7, 8)\n");
    printf("-i Input file (Using default path if NOT setting; available in mode 4, 7, 8) \n");
    printf("-o Output file (only available in mode 4)\n");
    printf("-e engine.so_path \n");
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

static EC_GROUP *create_EC_group(const char *p_hex, const char *a_hex,
                                 const char *b_hex, const char *x_hex,
                                 const char *y_hex, const char *order_hex,
                                 const char *cof_hex)
{
    BIGNUM *p = NULL;
    BIGNUM *a = NULL;
    BIGNUM *b = NULL;
    BIGNUM *g_x = NULL;
    BIGNUM *g_y = NULL;
    BIGNUM *order = NULL;
    BIGNUM *cof = NULL;
    EC_POINT *generator = NULL;
    EC_GROUP *group = NULL;
    int ok = 0;

    BN_hex2bn(&p, p_hex);
    BN_hex2bn(&a, a_hex);
    BN_hex2bn(&b, b_hex);

    group = EC_GROUP_new_curve_GFp(p, a, b, NULL);

    generator = EC_POINT_new(group);

    BN_hex2bn(&g_x, x_hex);
    BN_hex2bn(&g_y, y_hex);
    if(EC_POINT_set_affine_coordinates(group, generator, g_x, g_y, NULL) != 1) {
        printf("EC_POINT_set_affine_coordinates failed.\n");
        goto done;
    }

    BN_hex2bn(&order, order_hex);
    BN_hex2bn(&cof, cof_hex);
    if(EC_GROUP_set_generator(group, generator, order, cof) != 1) {
        printf("EC_GROUP_set_generator failed.\n");
        goto done;
    }

    ok = 1;
done:
    BN_free(p);
    BN_free(a);
    BN_free(b);
    BN_free(g_x);
    BN_free(g_y);
    EC_POINT_free(generator);
    BN_free(order);
    BN_free(cof);
    if (!ok) {
        EC_GROUP_free(group);
        group = NULL;
    }

    return group;
}

int main(int argc, char** argv) 
{
    unsigned char tbsa[32] = "SM2 Test sample";
    unsigned char *tbs = NULL, *pszInputText = NULL;
    unsigned char *pOutputText = NULL;
    size_t dwOutputTextSize = 0;
    char *szEnginePath = NULL, *szInputTextPath = NULL, *szOutputTextPath = NULL;
    char *szPrivateKeyPath = NULL, *szPublicKeyPath = NULL, *szSharedSecretPath = NULL, *szSignaturePath = NULL;
    char *szPrivateKeyPath2 = NULL, *szPublicKeyPath2 = NULL;
    FILE *fpInput = NULL, *fpPrivKey = NULL, *fpPubKey = NULL, *fpOut = NULL, *fpSign = NULL;
    EVP_PKEY *pkey = NULL, *pkey2 = NULL;;
    size_t dwSecretLen = 0, dwSecretLen2 = 0;
    size_t dwSignatureLen = 0;
    unsigned char *pSecret = NULL, *pSecret2 = NULL;
    unsigned char *pSignature = 0;
    EVP_PKEY_CTX *pGenCtx = NULL, *pGenCtx2 = NULL;
    EVP_MD_CTX *pMdCtx = NULL;

    EC_KEY *eckey = NULL, *eckey2 = NULL;
    const BIGNUM *pBNPrivateKey = NULL;
    const EC_POINT *pECPublicKey = NULL;
    BN_CTX *ctx = BN_CTX_new();
    char /**privkey = NULL,*/ *privkeyblob = NULL, *pubkey = NULL;
    char *privkeyblob2 = NULL, *pubkey2 = NULL;
    size_t buf_len = 0;

    int iInputFileDataSize = 0;
    int iEncrypt = 1;
    int bSign = 1;
    int ch = -1;
    ENGINE* e = NULL;
    int mode = 0;
    int ret = 0;

    while ((ch = getopt(argc, argv, "d:D:m:i:o:k:K:y:Y:x:s:e:h:")) != -1) {
        switch(ch) {
            case 'd':
                iEncrypt = atoi(optarg);
                break;
            case 'D':
                bSign = atoi(optarg);
                break;
            case 'm':
                mode = atoi(optarg);
                break;
            case 'i':
                szInputTextPath = strdup(optarg);
                break;
            case 'o':
                szOutputTextPath = strdup(optarg);
                break;                
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
                break;
            case 'y':
                szPrivateKeyPath2 = strdup(optarg);
                break;
            case 'Y':
                szPublicKeyPath2 = strdup(optarg);
                break;
            case 'x':
                szSharedSecretPath = strdup(optarg);
                break;
            case 's':
                szSignaturePath = strdup(optarg);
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

    if((eckey = EC_KEY_new()) == NULL) {
        printf("EC_KEY_new for eckey ERROR.\n");
        goto err;
    }

    const EC_GROUP * pSM2Group = 
        create_EC_group
        ("8542D69E4C044F18E8B92435BF6FF7DE457283915C45517D722EDB8B08F1DFC3",
         "787968B4FA32C3FD2417842E73BBFEFF2F3C848B6831D7E0EC65228B3937E498",
         "63E4C6D3B23B0C849CF84241484BFE48F61D59A5B16BA06E6E12D1DA27C5249A",
         "421DEBD61B62EAB6746434EBC3CC315E32220B3BADD50BDC4C4E6C147FEDD43D",
         "0680512BCBB42C07D47349D2153B70C4E5D7FDFCBFA36EA1A85841B9E46E09A2",
         "8542D69E4C044F18E8B92435BF6FF7DD297720630485628D5AE74EE7C32E79B7",
         "1");

    if(EC_KEY_set_group(eckey, pSM2Group) != 1) {
        printf("EC_KEY_set_group for eckey ERROR.\n");
        goto err;        
    }

    if(mode == MODE_SM2KEX_COMPARE_SHARE_SECRET || mode == MODE_SM2KEX_GENERATE_SHARE_SECRET) {
        if((eckey2 = EC_KEY_new()) == NULL) {
            printf("EC_KEY_new for eckey2 ERROR.\n");
            goto err;
        }

        if(EC_KEY_set_group(eckey2, pSM2Group) != 1) {
            printf("EC_KEY_set_group for eckey2 ERROR.\n");
            goto err;
        }
    }

    if(mode == MODE_SM2_KEYGEN_FOR_SM2ENC || mode == MODE_SM2_KEYGEN_FOR_SM2KEX || mode == MODE_SM2_KEYGEN_FOR_SM2DSA)
    {
        unsigned int* pSm2Mode = NULL;

        // pSm2Mode = 1 : SM2enc , pSm2Mode = 2 : SM2Kex , pSm2Mode = 3 : SM2DSA
        if( (pSm2Mode = (unsigned int*)EC_KEY_get_ex_data(eckey, 3) ) == NULL ) {
            printf("%s(): Ex data 3 (pSm2Mode) is NULL!\n", __func__);
            goto err;
        }
        *pSm2Mode = mode;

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

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(privkeyblob, sizeof(char), BN_num_bytes(pBNPrivateKey)*2, fpPrivKey);
        printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEYBLOB_FILE_NAME);
        //printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEY_FILE_NAME);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        fwrite(pubkey, sizeof(char), buf_len*2, fpPubKey);
        printf("Public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
        fclose(fpPrivKey);
        fclose(fpPubKey);
    }

    // mode 4 for SM2enc
    // mode 5, 6 for SM2kex
    // mode 5 : Input 2 key pair and exchange public key to each other, then compare generated shared secret is the same or not.
    // mode 6 : Only input 1 key pair and 1 peer public key, then generate shared secret into file.
    // mode 7 for SM2dsa no-hashed data
    // mode 8 for SM2dsa hashed data
    if (mode == MODE_SM2ENC ||
        mode == MODE_SM2KEX_COMPARE_SHARE_SECRET || mode == MODE_SM2KEX_GENERATE_SHARE_SECRET ||
        mode == MODE_SM2DSA_SIGN_NOHASH || mode == MODE_SM2DSA_SIGN_HASH) {
        EC_POINT *point = EC_POINT_new(EC_KEY_get0_group(eckey));
        int iPrivateBlobFileSize = 0;
        int iPublicFileSize = 0;

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key file is NOT available.\n ");
            goto err;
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

            BN_hex2bn(sfzutf_discard_const(&pBNPrivateKey),privkeyblob);
            EC_KEY_set_private_key(eckey, pBNPrivateKey);
        }
        fclose(fpPrivKey);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("Public key file is NOT available.\n ");
            goto err;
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
            }

            if(EC_POINT_hex2point(EC_KEY_get0_group(eckey), pubkey, point, ctx) == NULL) {
                printf("EC_POINT_hex2point failed.\n");
            }
            EC_KEY_set_public_key(eckey, point);
            EC_POINT_free(point);
        }
        fclose(fpPubKey);

        // Kex mode need to load another key pair.
        if(mode == MODE_SM2KEX_COMPARE_SHARE_SECRET || mode == MODE_SM2KEX_GENERATE_SHARE_SECRET) {
            if(eckey2 == NULL) {
                printf("eckey2 is NULL. Must do EC_KEY_new for eckey2.\n ");
                goto err;
            }

            if((point = EC_POINT_new(EC_KEY_get0_group(eckey2))) == NULL) {
                printf("EC_POINT_new failed.\n ");
                goto err;
            }

            if(mode == MODE_SM2KEX_COMPARE_SHARE_SECRET) {
                if(szPrivateKeyPath2 == NULL) {
                    fpPrivKey = fopen (DEFAULT_PRIVKEYBLOB_FILE_NAME_2,"rb");
                } else {
                    fpPrivKey = fopen (szPrivateKeyPath2,"rb");
                }

                if(fpPrivKey == NULL) {
                    printf("Private key for second key pair is NOT available.\n ");
                    goto err;
                }

                fseek(fpPrivKey, 0L, SEEK_END);
                if ((iPrivateBlobFileSize = ftell(fpPrivKey)) == -1) {
                    printf("Read Private Key blob file size error.\n ");
                    fclose(fpPrivKey);
                    goto err;
                }
                rewind(fpPrivKey);

                privkeyblob2 = OPENSSL_malloc(sizeof(char) * (iPrivateBlobFileSize+1));
                if (privkeyblob2) {
                    memset(privkeyblob2, 0, (iPrivateBlobFileSize+1));
                    ret = fread(privkeyblob2, sizeof(char), (iPrivateBlobFileSize+1), fpPrivKey);
                    if (ret == 0) {
                        printf("Read priv_keyblob fail\n");
                    }

                    BN_hex2bn(sfzutf_discard_const(&pBNPrivateKey),privkeyblob2);
                    EC_KEY_set_private_key(eckey2, pBNPrivateKey);
                }
                fclose(fpPrivKey);
            }

            if(szPublicKeyPath2 == NULL) {
                fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME_2,"rb");
            } else {
                fpPubKey = fopen (szPublicKeyPath2,"rb");
            }

            if(fpPubKey == NULL) {
                printf("Public key file is NOT available.\n ");
                goto err;
            }

            fseek(fpPubKey, 0L, SEEK_END);
            if ((iPublicFileSize = ftell(fpPubKey)) == -1) {
                printf("Read Public Key file size error.\n ");
                fclose(fpPubKey);
                goto err;
            }
            rewind(fpPubKey);

            pubkey2 = OPENSSL_malloc(sizeof(char) *(iPublicFileSize+1));
            if (pubkey2) {
                memset(pubkey2, 0, (iPublicFileSize+1));
                ret = fread(pubkey2, (iPublicFileSize), 1, fpPubKey);
                if (ret == 0) {
                    printf("Read pub_key fail\n");
                }

                if(EC_POINT_hex2point(EC_KEY_get0_group(eckey2), pubkey2, point, ctx) == NULL) {
                    printf("EC_POINT_hex2point failed.\n");
                }
                EC_KEY_set_public_key(eckey2, point);
                EC_POINT_free(point);
            }
            fclose(fpPubKey);
        }

        if(mode == MODE_SM2ENC) {
            pkey = EVP_PKEY_new();

            if(EVP_PKEY_assign_EC_KEY(pkey, eckey) != 1) {
                printf("EVP_PKEY_assign_EC_KEY failed.\n");
                goto err;
            }

            if(EVP_PKEY_set_alias_type(pkey, EVP_PKEY_SM2) != 1) {
                printf("EVP_PKEY_set_alias_type failed.\n ");
                goto err;
            }

            if((pGenCtx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
                printf("Generate new EVP_PKEY_CTX with generated pkey failed.\n ");
                goto err;
            }

            if(iEncrypt == 1) {
                // Load plain text
                if((fpInput = fopen(szInputTextPath,"rb")) == NULL) {
                    printf("Use the default message \"%s\"\n", tbsa);
                    iInputFileDataSize = sizeof(tbsa);
                    tbs = calloc(1, iInputFileDataSize);
                    memcpy(tbs, tbsa, iInputFileDataSize);
                } else {
                    fseek(fpInput, 0L, SEEK_END);
                    if ((iInputFileDataSize = ftell(fpInput)) == -1) {
                        printf("Read input file size error.\n ");
                        goto err;
                    } else {
                        rewind(fpInput);
                    }

                    tbs = calloc(1, iInputFileDataSize);
                    ret = fread(tbs, 1, iInputFileDataSize,fpInput);
                    if (ret == 0) {
                        printf("Read plain text fail\n");
                    }

                    fclose(fpInput);
                }

                if(EVP_PKEY_encrypt_init(pGenCtx) <= 0) {
                    printf("EVP_PKEY_encrypt_init failed.\n");
                    goto err;
                }

                if(EVP_PKEY_encrypt(pGenCtx, pOutputText, &dwOutputTextSize, tbs, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_encrypt failed.\n");
                    goto err;
                }

                pOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

                if(EVP_PKEY_encrypt(pGenCtx, pOutputText, &dwOutputTextSize, tbs, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_encrypt failed.\n");
                    goto err;
                }

                // Write generated cipher text into file.
                if(szOutputTextPath == NULL) {
                    fpOut = fopen (DEFAULT_OUTPUT_FILE_NAME,"wb");
                } else {
                    fpOut = fopen (szOutputTextPath,"wb");
                }
                fwrite(pOutputText, sizeof(char), dwOutputTextSize, fpOut);
                printf("SM2 encrypted data has been save to %s.\n", (szOutputTextPath!=NULL)?szOutputTextPath:DEFAULT_OUTPUT_FILE_NAME);
                fclose(fpOut);
            } else if(iEncrypt == 0) {

                if(szInputTextPath == NULL) {
                    fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
                } else {
                    fpInput = fopen (szInputTextPath,"rb");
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

                int test;
                if((test = EVP_PKEY_decrypt_init(pGenCtx)) <= 0) {
                    printf("EVP_PKEY_decrypt_init failed. test = %d\n", test);
                    goto err;
                }

                if(EVP_PKEY_decrypt(pGenCtx, pOutputText, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_dncrypt failed.\n");
                    goto err;
                }

                pOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

                if(EVP_PKEY_decrypt(pGenCtx, pOutputText, &dwOutputTextSize, pszInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_dncrypt failed.\n");
                    goto err;
                }

                // Write generated cipher text into file.
                if(szOutputTextPath == NULL) {
                    fpOut = fopen (DEFAULT_OUTPUT_FILE_NAME,"wb");
                } else {
                    fpOut = fopen (szOutputTextPath,"wb");
                }
                fwrite(pOutputText, sizeof(char), dwOutputTextSize, fpOut);
                printf("SM2 decrypted data has been save to %s.\n", (szOutputTextPath!=NULL)?szOutputTextPath:DEFAULT_OUTPUT_FILE_NAME);
                fclose(fpOut);
            }
        } else if (mode == MODE_SM2KEX_COMPARE_SHARE_SECRET || mode == MODE_SM2KEX_GENERATE_SHARE_SECRET ) {
            pkey = EVP_PKEY_new();
            pkey2 = EVP_PKEY_new();

            if(EVP_PKEY_assign_EC_KEY(pkey, eckey) != 1) {
                printf("EVP_PKEY_assign_EC_KEY for eckey failed.\n");
                goto err;
            }

            if(EVP_PKEY_assign_EC_KEY(pkey2, eckey2) != 1) {
                printf("EVP_PKEY_assign_EC_KEY for eckey2 failed.\n");
                goto err;
            }

            if(EVP_PKEY_set_alias_type(pkey, EVP_PKEY_SM2) != 1) {
                printf("EVP_PKEY_set_alias_type failed.\n ");
                goto err;
            }

            if(EVP_PKEY_set_alias_type(pkey2, EVP_PKEY_SM2) != 1) {
                printf("EVP_PKEY_set_alias_type failed.\n ");
                goto err;
            }

            if((pGenCtx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
                printf("Generate new EVP_PKEY_CTX pGenCtx with generated pkey failed.\n ");
                goto err;
            }

            // Gen shared secret 1
            if (EVP_PKEY_derive_init(pGenCtx) != 1) {
                printf("EVP_PKEY_derive_init error.\n");
                goto err;
            }

            if (EVP_PKEY_derive_set_peer(pGenCtx, pkey2) != 1) {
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

            if(mode == MODE_SM2KEX_COMPARE_SHARE_SECRET) {
                // Gen shared secret 2
                if((pGenCtx2 = EVP_PKEY_CTX_new(pkey2, e)) == NULL) {
                    printf("Generate new EVP_PKEY_CTX pGenCtx2 with generated pkey failed.\n ");
                    goto err;
                }

                if (EVP_PKEY_derive_init(pGenCtx2) != 1) {
                    printf("EVP_PKEY_derive_init error.\n");
                    goto err;
                }

                if (EVP_PKEY_derive_set_peer(pGenCtx2, pkey) != 1) {
                    printf("EVP_PKEY_derive_set_peer error. \n");
                    goto err;
                }

                if (EVP_PKEY_derive(pGenCtx2, NULL, &dwSecretLen2) != 1) {
                    printf("EVP_PKEY_derive error.\n");
                    goto err;
                }

                if(dwSecretLen2 > 0) {
                    pSecret2 = (unsigned char*)calloc(1, dwSecretLen2);
                }

                if(pSecret2 == NULL) {
                    printf("Allocate pSecret2 failed.\n");
                    goto err;
                }

                if (EVP_PKEY_derive(pGenCtx2, pSecret2, &dwSecretLen2) != 1) {
                    printf("EVP_PKEY_derive error.\n");
                    goto err;
                }

                // Compared the content of two shared secrets are the same or not.
                if((dwSecretLen == dwSecretLen2) && !memcmp(pSecret, pSecret2, dwSecretLen)) {
                    printf("Gererate SM2 key exchange shared secret success!\n");
                } else {
                    printf("Gererate SM2 key exchange shared secret failed!\n");
                }
            } else {
                if(szSharedSecretPath == NULL) {
                    fpOut = fopen (DEFAULT_SHARED_SECRET_FILE_NAME,"wb");
                } else {
                    fpOut = fopen (szSharedSecretPath,"wb");
                }

                fwrite(pSecret, sizeof(char), dwSecretLen, fpOut);
                printf("shared secret has been save to %s.\n", (szSharedSecretPath!=NULL)?szSharedSecretPath:DEFAULT_SHARED_SECRET_FILE_NAME);
                fclose(fpOut);
            }
        } else if ((mode == MODE_SM2DSA_SIGN_NOHASH) || (mode == MODE_SM2DSA_SIGN_HASH)) {

            if(szInputTextPath == NULL) {
                fpInput = fopen (DEFAULT_INPUT_FILE_NAME,"rb");
            } else {
                fpInput = fopen (szInputTextPath,"rb");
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

            // Verify mode : Need to load signature file.
            if(bSign == 0) {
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

                dwSignatureLen = (size_t)iSignatureFileDataSize;
                fclose(fpSign);
            }

            pkey = EVP_PKEY_new();
            pMdCtx = EVP_MD_CTX_new();

            if(EVP_PKEY_assign_EC_KEY(pkey, eckey) != 1) {
                printf("EVP_PKEY_assign_EC_KEY failed.\n");
                goto err;
            }

            if(EVP_PKEY_set_alias_type(pkey, EVP_PKEY_SM2) != 1) {
                printf("EVP_PKEY_set_alias_type failed.\n ");
                goto err;
            }

            if(bSign == 1) {
                if(mode == MODE_SM2DSA_SIGN_NOHASH) {
                    if((pGenCtx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
                        printf("Generate new EVP_PKEY_CTX with generated pkey failed.\n ");
                        goto err;
                    }

                    if(EVP_PKEY_sign_init(pGenCtx) <= 0) {
                        printf("EVP_PKEY_sign_init failed!\n");
                        goto err;
                    }

                    if(EVP_PKEY_sign(pGenCtx, NULL, &dwSignatureLen, pszInputText, iInputFileDataSize) <= 0) {
                        printf("Get signature size failed!\n");
                        goto err;
                    }

                    pSignature = calloc(1, dwSignatureLen);

                    if(!pSignature) {
                        printf("Allocate signature failed!\n");
                        goto err;
                    }

                    if(EVP_PKEY_sign(pGenCtx, pSignature, &dwSignatureLen, pszInputText, iInputFileDataSize) <= 0) {
                        printf("EVP_PKEY_sign failed!\n");
                        goto err;
                    }
                } else {
                    //mode == MODE_SM2DSA_SIGN_HASH
                    if (EVP_DigestSignInit(pMdCtx, NULL, EVP_sm3(), e, pkey) != 1) {
                        printf("EVP_DigestSignInit error.\n");
                        goto err;
                    }

                    if(EVP_DigestSign(pMdCtx, NULL, &dwSignatureLen, pszInputText, iInputFileDataSize) <= 0) {
                        printf("Get signature size failed!\n");
                        goto err;
                    }

                    pSignature = calloc(1, dwSignatureLen);

                    if(!pSignature) {
                        printf("Allocate signature failed!\n");
                        goto err;
                    }

                    if(EVP_DigestSign(pMdCtx, pSignature, &dwSignatureLen, pszInputText, iInputFileDataSize) <= 0) {
                        printf("EVP_PKEY_sign failed!\n");
                        goto err;
                    }
                    /*
                    if (EVP_DigestSignInit(pMdCtx, NULL, EVP_sm3(), e, pkey) != 1) {
                        printf("EVP_DigestSignInit error.\n");
                        goto err;
                    }

                    if (EVP_DigestSignUpdate(pMdCtx, tbs, iInputFileDataSize) != 1) {
                        printf("EVP_DigestSignUpdate error.\n");
                        goto err;
                    }

                    if (EVP_DigestSignFinal(pMdCtx, NULL, &dwSignatureLen) != 1) {
                        printf("EVP_DigestSignFinal error.\n");
                        goto err;
                    }

                    pSignature = (unsigned char *)calloc(sizeof(unsigned char), dwSignatureLen);

                    if (EVP_DigestSignFinal(pMdCtx, pSignature, &dwSignatureLen) != 1) {
                        printf("EVP_DigestSignFinal error.\n");
                        goto err;
                    }
                    */
                }

                if(szSignaturePath == NULL) {
                    fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
                } else {
                    fpSign = fopen (szSignaturePath,"wb");
                }

                fwrite(pSignature, sizeof(char), dwSignatureLen, fpSign);
                printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
                fclose(fpSign);
            } else if(bSign == 0) {
                if(mode == MODE_SM2DSA_SIGN_NOHASH) {
                    if((pGenCtx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
                        printf("Generate new EVP_PKEY_CTX with generated pkey failed.\n ");
                        goto err;
                    }

                    if(EVP_PKEY_verify_init(pGenCtx) <= 0) {
                        printf("EVP_PKEY_verify_init failed!\n");
                        goto err;
                    }

                    if(EVP_PKEY_verify(pGenCtx, pSignature, dwSignatureLen, pszInputText, iInputFileDataSize) != 1) {
                        printf("EVP_PKEY_verify failed!\n");
                        goto err;
                    } else {
                        printf("EVP_PKEY_verify Success!\n");
                    }
                } else {
                    //mode == MODE_SM2DSA_SIGN_HASH
                    if(EVP_DigestVerifyInit(pMdCtx, NULL, EVP_sm3(), e, pkey) <= 0) {
                        printf("EVP_DigestVerifyInit failed!\n");
                        goto err;
                    }

                    if(EVP_DigestVerify(pMdCtx, pSignature, dwSignatureLen, pszInputText, iInputFileDataSize) != 1) {
                        printf("EVP_DigestVerify failed!\n");
                        goto err;
                    } else {
                        printf("EVP_DigestVerify Success!\n");
                    }
                }
            } else {
                printf("SM2dsa mode (-D) set error!\n");
                goto err;
            }
        }
    }

err:
    if(pGenCtx != NULL) {
        EVP_PKEY_CTX_free(pGenCtx);  
    }

    if(pGenCtx2 != NULL) {
        EVP_PKEY_CTX_free(pGenCtx2);
    }

    if(pMdCtx != NULL) {
        EVP_MD_CTX_free(pMdCtx);
    }

    if (szInputTextPath != NULL)
        free(szInputTextPath);
    if (szOutputTextPath != NULL)
        free(szOutputTextPath);
    if(szPrivateKeyPath != NULL)
        free(szPrivateKeyPath);
    if(szPrivateKeyPath2 != NULL)
        free(szPrivateKeyPath2);
    if(szPublicKeyPath != NULL)
        free(szPublicKeyPath);
    if(szPublicKeyPath2 != NULL)
        free(szPublicKeyPath2);
    if(szSharedSecretPath!= NULL)
        free(szSharedSecretPath);
    if (szEnginePath != NULL) {
        ENGINE_cleanup();
        free(szEnginePath);
    }

    if(tbs)
        free(tbs);

    if(pOutputText)
        free(pOutputText);

    if(pszInputText)
        free(pszInputText);

    if(privkeyblob)
        free(privkeyblob);

    if(privkeyblob2)
        free(privkeyblob2);

    if(pubkey)
        free(pubkey);

    if(pubkey2)
        free(pubkey2);

    if(pSecret)
        free(pSecret);

    if(pSecret2)
        free(pSecret2);

    if(pSignature)
        free(pSignature);
}
