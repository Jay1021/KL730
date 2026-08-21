#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <openssl/bn.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/engine.h>

#define DEFAULT_EDDSA_PRIVKEY_FILE_NAME	"eddsa_private_key.txt"
#define DEFAULT_EDDSA_PUBKEY_FILE_NAME	"eddsa_public_key.txt"
#define DEFAULT_EDDSA_SIGNATURE_FILE_NAME	"eddsa_signature.txt"
#define DEFAULT_X25519_PRIVKEY_FILE_NAME	"x25519_private_key.txt"
#define DEFAULT_X25519_PUBKEY_FILE_NAME	"x25519_public_key.txt"
#define DEFAULT_X25519_PUBKEY_FILE_NAME_2 "x25519_public_key2.txt"
#define DEFAULT_X25519_SHARED_SECRET_FILE_NAME	"x25519_sharedsecret.txt"
#define X25519_KEYLEN        32
#define X448_KEYLEN          56
#define ED25519_KEYLEN       32
#define ED448_KEYLEN         57

#define MODE_EDDSA_KEYGEN                         2
#define MODE_EDDSA_SIGN_WITH_PRIVKEY_BLOB         3
#define MODE_EDDSA_SIGN_WITH_PRIVKEY_RAW          4
#define MODE_EDDSA_VERIFY                         6
#define MODE_X25519_KEYGEN                        8
#define MODE_X25519_GENERATE_SHARE_SECRET         9

static void help(char* app)
{
    printf("Usage: %s \n", app);
    //printf("-m 1. Generate private/public key and do sign and verify simultaneously.\n");
    printf("   -m 2. Only do keygen to generate private keyblob and public key pair into files.\n");
    printf("      3: Read private key blob and public key from corresponded files, then do sign and write signature data into file.\n");
    printf("      4: Read private key and public key from corresponded files, then do sign and write signature data into file.\n");
    //printf("      5: Read private PEM key from file then do sign, and write signature data into file.\n");
    printf("      6: Read signature file and public key file then do verify.\n");
    //printf("      7: Read signature file and public PEM key file then do verify.\n");
    printf("      8: Generate x25519 private/public key pair and write into files.\n");
    printf("      9: Read a pair private/public key and one peer public key from files and do x25519 kex, then write shared secret into file. (-Y is available in this mode)\n");
    printf("   -k private_key_file (Using default path if not setting)\n");
    printf("   -K public_key_file (Using default path if not setting)\n");
    printf("   -Y Secondary public_key_file (Using default path if not setting; only available in mode 9)\n");
    printf("   -x shared secret file (Using default path if not setting; only available in mode 8, 9)\n");
    printf("   -s signature file (Using default path if not setting; only available in mode 3, 4, 6)\n");
    printf("   -t plain_text_file (Using default plain text for NOT setting this argument \n");
    printf("   -e engine.so_path \n");
    printf("   -h help \n");
}

typedef struct {
    unsigned char pubkey[ED448_KEYLEN];
    unsigned char *privkey;
} ED25519_KEY;

int main(int argc, char** argv) {
    char *szEnginePath = NULL, *szPlainTextPath = NULL, *szPrivateKeyPath = NULL, *szPublicKeyPath = NULL, *szPublicKeyPath2 = NULL;
    char *szSharedSecretPath = NULL, *szSignaturePath = NULL;
    int ch = -1;
    ENGINE* e = NULL;
    int mode = 0;
    FILE *fp = NULL, *fpPrivKey = NULL, *fpPubKey = NULL, *fpPubKey2 = NULL, *fpSign_file = NULL, *fpX25519SSfile = NULL;
    ED25519_KEY *ptKey = NULL;
    EVP_PKEY *pkey = NULL, *pkey2 = NULL;
    uint8_t *pGetPrivKey = NULL, *pGetPubKey = NULL, *pGetSign = NULL;
    size_t privKeyLen = 0, sigLen = 0;
    EVP_MD_CTX *mctx = NULL;
    EVP_PKEY_CTX *pctx = NULL, *pctx2 = NULL;
    //EVP_PKEY_CTX *new_pctx = NULL;
    size_t dwSecretLen = 0;
    unsigned char *pSecret = NULL;
    unsigned char tbsa[128] = "EDDSA Test sample";
    unsigned char *tbs = NULL;
    unsigned char *buf_out = NULL;
    unsigned char *privkeyblob = NULL, *pubkey = NULL, *peerpubkey = NULL;
    int iInputFileDataSize = 0, iInputSig = 0;
    size_t outl = 0;
    int bUsingPrivBlob = 0;
    int ret = 0;

    while ((ch = getopt(argc, argv, "m:t:e:k:K:Y:x:s:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 't':
                szPlainTextPath = strdup(optarg);
                break;
            case 'e':
                szEnginePath = strdup(optarg);
                break;
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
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

    if(mode < 1 || mode > 9) {
        printf("Mode setting error. Must be 1~9.\n");
        exit(EXIT_FAILURE);
    }

    privKeyLen = ED25519_KEYLEN;

// Generate key, do sign and verify simultaneously.
#if 0
    if(mode == 1) {
        //if(curve_type == 1) {
            pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
        //}

        /*
        else if (curve_type == 2) {
            pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED448, NULL);
        } else if (curve_type == 3) {
            pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_X25519, NULL);
        } else if (curve_type == 4) {
            pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_X448, NULL);
        } else{
            printf("Curve type setting error. Must be 1(ED25519) or 2(ED448).\n");
        }
        */

        // Load plain text
        if((fp = fopen(szPlainTextPath,"rb")) == NULL) {
            printf("Use the default message \"%s\"\n", tbsa);
            iInputFileDataSize = sizeof(tbsa);
            tbs = calloc(1, iInputFileDataSize);
            memcpy(tbs, tbsa, iInputFileDataSize);
        } else {
            fseek(fp, 0L, SEEK_END);
            if ((iInputFileDataSize = ftell(fp)) == -1) {
                printf("Read input file size error.\n ");
                goto err;
            } else {
                rewind(fp);
            }

            tbs = calloc(1, iInputFileDataSize);
            ret = fread(tbs, 1, iInputFileDataSize,fp);
            if (ret == 0) {
                printf("Read plain text fail\n");
            }

            fclose(fp);
        }

        // Do keygen
        if(EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("EVP_PKEY_keygen_init failed.\n");
            goto err;
        }
        if(EVP_PKEY_keygen(pctx, &pkey) <= 0) {
            printf("EVP_PKEY_keygen failed.\n");
            goto err;
        }

        // Assign generated pkey to new pkey_ctx.
        if((new_pctx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
            printf("111EVP_PKEY_CTX_new ERROR.\n");
            goto err;
        }

        // Assign new data from old pkey_ctx to new pkey_ctx
        EVP_PKEY_CTX_set_data(new_pctx, EVP_PKEY_CTX_get_data(pctx));

        // Using generated new pkey_ctx to do sign
        if((EVP_PKEY_sign_init(new_pctx)) <= 0) {
            printf("EVP_PKEY_sign_init failed!\n");
            goto err;
        }

        if(EVP_PKEY_sign(new_pctx, NULL, &sigLen, tbs, iInputFileDataSize) <= 0) {
            printf("Get signature size failed!\n");
            goto err;
        }

        pGetSign = calloc(1, sigLen);
        if(!pGetSign) {
            printf("Allocate signature failed!\n");
            goto err;
        }

        if(EVP_PKEY_sign(new_pctx, pGetSign, &sigLen, tbs, iInputFileDataSize) <= 0) {
            printf("EVP_PKEY_sign failed!\n");
            goto err;
        }

        // Using generated new pkey_ctx and signature assigned by EVP_PKEY_sign to do verify
        if((ret = EVP_PKEY_verify_init(new_pctx)) <= 0) {
            printf("EVP_PKEY_verify_init failed!(%d)\n", ret);
            goto err;
        }
        ret = EVP_PKEY_verify(new_pctx, pGetSign, sigLen, tbs, iInputFileDataSize);

        if(ret == 1) {
            printf("EDDSA verify PASS.\n");
        } else {
            printf("EDDSA verify FAILED or ERROR happened.\n");
        }
    }
#endif
    if(mode == MODE_EDDSA_KEYGEN) {
        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, e);

        // Do keygen
        if(EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("EVP_PKEY_keygen_init failed.\n");
            goto err;
        }
        if(EVP_PKEY_keygen(pctx, &pkey) <= 0) {
            printf("EVP_PKEY_keygen failed.\n");
            goto err;
        } else {
            printf("Private key blob and public key generate successfully.\n");
        }

        ptKey = (ED25519_KEY *)EVP_PKEY_get0(pkey);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_EDDSA_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(ptKey->privkey, sizeof(char), privKeyLen + 20, fpPrivKey);
        printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_EDDSA_PRIVKEY_FILE_NAME);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_EDDSA_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        fwrite(ptKey->pubkey, sizeof(char), privKeyLen, fpPubKey);
        printf("Public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_EDDSA_PUBKEY_FILE_NAME);
        fclose(fpPrivKey);
    }

    if (mode == MODE_EDDSA_SIGN_WITH_PRIVKEY_BLOB || mode == MODE_EDDSA_SIGN_WITH_PRIVKEY_RAW /*|| mode == 5*/)
    {
        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_EDDSA_PRIVKEY_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key file is NOT available.\n ");
            goto err;
        }

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_EDDSA_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("Public key file is NOT available.\n ");
            goto err;
        }

        if(mode == MODE_EDDSA_SIGN_WITH_PRIVKEY_BLOB) {
            int iReadPrivBlobFileSize = 0;
            int iReadPubFileSize = 0;
            pkey = EVP_PKEY_new();
            ptKey = calloc(1, sizeof(ED25519_KEY));

            fseek(fpPrivKey, 0L, SEEK_END);
            if ((iReadPrivBlobFileSize = ftell(fpPrivKey)) == -1) {
                printf("Read Private Key file size error.\n ");
                fclose(fpPrivKey);
                goto err;
            }
            rewind(fpPrivKey);

            pGetPrivKey = OPENSSL_malloc(sizeof(char) * iReadPrivBlobFileSize);
            if(pGetPrivKey == NULL) {
                printf("Allocate pGetPrivKey failed\n");
                goto err;
            }
            memset(pGetPrivKey, 0, iReadPrivBlobFileSize);
            ret = fread(pGetPrivKey, sizeof(char), iReadPrivBlobFileSize, fpPrivKey);
            if (ret == 0 || pGetPrivKey == NULL) {
                printf("Read priv_key blob failed\n");
                goto err;
            }

            fseek(fpPubKey, 0L, SEEK_END);
            if ((iReadPubFileSize = ftell(fpPubKey)) == -1) {
                printf("Read Public Key file size error.\n ");
                goto err;
            }
            rewind(fpPubKey);

            pGetPubKey = OPENSSL_malloc(sizeof(char) * iReadPubFileSize);
            if(pGetPubKey == NULL) {
                printf("Allocate pGetPubKey failed\n");
                goto err;
            }
            memset(pGetPubKey, 0, iReadPubFileSize);
            ret = fread(pGetPubKey, sizeof(char), iReadPubFileSize, fpPubKey);
            if (ret == 0 || pGetPubKey == NULL) {
                printf("Read pub_key failed\n");
                goto err;
            }

            ptKey->privkey = calloc(1, iReadPrivBlobFileSize);
            memcpy(ptKey->privkey, pGetPrivKey, iReadPrivBlobFileSize);
            memcpy(ptKey->pubkey, pGetPubKey, iReadPubFileSize);

            if(EVP_PKEY_assign(pkey, EVP_PKEY_ED25519, ptKey) <= 0) {
                printf("EVP_PKEY_assign failed.\n");
                goto err;
            }
        } else if(mode == MODE_EDDSA_SIGN_WITH_PRIVKEY_RAW) {
            int iReadPrivFileSize = 0;

            fseek(fpPrivKey, 0L, SEEK_END);
            if ((iReadPrivFileSize = ftell(fpPrivKey)) == -1) {
                printf("Read Private Key file size error.\n ");
                fclose(fpPrivKey);
                goto err;
            }
            rewind(fpPrivKey);

            pGetPrivKey = OPENSSL_malloc(sizeof(char) * iReadPrivFileSize);
            if(pGetPrivKey == NULL) {
                printf("Allocate pGetPrivKey failed\n");
                goto err;
            }
            memset(pGetPrivKey, 0, iReadPrivFileSize);
            ret = fread(pGetPrivKey, sizeof(char), iReadPrivFileSize, fpPrivKey);
            if (ret == 0) {
                printf("Read priv_key failed\n");
                goto err;
            }

            pkey = EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, e, pGetPrivKey, iReadPrivFileSize);

            if(pGetPrivKey)
                OPENSSL_free(pGetPrivKey);
        } else {
            // mode == 5
            PEM_read_PUBKEY(fpPubKey, &pkey, NULL, NULL);
            PEM_read_PrivateKey(fpPrivKey, &pkey, NULL, NULL);
        }

        if((pctx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
            printf("EVP_PKEY_CTX_new ERROR. (Maybe the format of keys are incorrect?)\n");
            goto err;
        }

        if(mode == MODE_EDDSA_SIGN_WITH_PRIVKEY_BLOB) {
            // Using app_data to notify we are using private key blob, not RAW private key.
            bUsingPrivBlob = 1;
            EVP_PKEY_CTX_set_app_data(pctx, &bUsingPrivBlob);
        } else {
            // Using app_data to notify we are using RAW private key, not private key blob.
            bUsingPrivBlob = 0;
            EVP_PKEY_CTX_set_app_data(pctx, &bUsingPrivBlob);
        }

        if(e) {
            if(EVP_PKEY_sign_init(pctx) <= 0) {
                printf("EVP_PKEY_sign_init failed!\n");
                goto err;
            }

            // Load plain text
            if((fp = fopen(szPlainTextPath,"rb")) == NULL) {
                printf("Use the default message \"%s\"\n", tbsa);
                iInputFileDataSize = sizeof(tbsa);
                tbs = calloc(1, iInputFileDataSize);
                memcpy(tbs, tbsa, iInputFileDataSize);
            } else {
                fseek(fp, 0L, SEEK_END);
                if ((iInputFileDataSize = ftell(fp)) == -1) {
                    printf("Read input file size error.\n ");
                    goto err;
                } else {
                    rewind(fp);
                }

                tbs = calloc(1, iInputFileDataSize);
                ret = fread(tbs, 1, iInputFileDataSize,fp);
                if (ret == 0) {
                    printf("Read plain text fail\n");
                }

                fclose(fp);
            }

            if(EVP_PKEY_sign(pctx, NULL, &sigLen, tbs, iInputFileDataSize) <= 0) {
                printf("Get signature size failed!\n");
                goto err;
            }

            pGetSign = calloc(1, sigLen);

            if(!pGetSign) {
                printf("Allocate signature failed!\n");
                goto err;
            }

            if(EVP_PKEY_sign(pctx, pGetSign, &sigLen, tbs, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_sign failed!\n");
                goto err;
            }

            if(szSignaturePath == NULL) {
                fpSign_file = fopen (DEFAULT_EDDSA_SIGNATURE_FILE_NAME,"wb");
            } else {
                fpSign_file = fopen (szSignaturePath,"wb");
            }

            fwrite((void*)pGetSign, sigLen, 1, fpSign_file);
            fflush(fpSign_file);
            fclose(fpSign_file);
            printf("Signature file generated successfully and save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_EDDSA_SIGNATURE_FILE_NAME);

        } else {
            if((mctx = EVP_MD_CTX_new()) == NULL) {
                printf("EVP_MD_CTX_new ERROR.\n");
                goto err;
            }
            EVP_MD_CTX_init(mctx);

            ret = EVP_DigestSignInit(mctx, &pctx, NULL, e, pkey);

            if(ret <= 0) {
                printf("EVP_DigestSignInit failed!\n");
                goto err;
            }

            ret = EVP_DigestSign(mctx, NULL, &sigLen, tbs, iInputFileDataSize);

            if(ret <= 0) {
                printf("EVP_DigestSignInit failed!\n");
                goto err;
            }

            printf("Required sigLen = %lu\n", sigLen);

            pGetSign = calloc(1, sigLen);

            if(!pGetSign) {
                printf("Allocate signature failed!\n");
                goto err;
            }

            if(EVP_DigestSign(mctx, pGetSign, &sigLen, tbs, iInputFileDataSize) <= 0) {
                printf("EVP_DigestSign failed!\n");
                goto err;
            } else {
                printf("EVP_DigestSign successful!\n");
            }
        }
    }

    if(mode == MODE_EDDSA_VERIFY /*|| mode == 7*/) {
        // Read signature data from file (Only on mode 6, 7)
        if(szSignaturePath == NULL) {
            fpSign_file = fopen (DEFAULT_EDDSA_SIGNATURE_FILE_NAME,"rb");
        } else {
            fpSign_file = fopen (szSignaturePath,"rb");
        }

        if(fpSign_file == NULL) {
            printf("Signature file is NOT available.\n");
            goto err;
        }

        fseek(fpSign_file, 0L, SEEK_END);
        if ((iInputSig = ftell(fpSign_file)) == -1) {
            printf("Read input file size error.\n ");
            goto err;
        } else {
            rewind(fpSign_file);
            sigLen = (int)iInputSig;
        }

        pGetSign = calloc(1, sigLen);

        if(!pGetSign) {
            printf("Allocate signature failed!\n");
            goto err;
        }

        ret = fread(pGetSign, sigLen, 1, fpSign_file);
        if (ret == 0) {
            printf("Read signature file fail\n");
            goto err;
        }
        fclose(fpSign_file);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_EDDSA_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(mode == MODE_EDDSA_VERIFY) {
            int iReadPubFileSize = 0;
            pkey = EVP_PKEY_new();
            ptKey = calloc(1, sizeof(ED25519_KEY));

            fseek(fpPubKey, 0L, SEEK_END);
            if ((iReadPubFileSize = ftell(fpPubKey)) == -1) {
                printf("Read Public Key file size error.\n ");
                goto err;
            }
            rewind(fpPubKey);

            pGetPubKey = OPENSSL_malloc(sizeof(char) * iReadPubFileSize);
            if(pGetPubKey == NULL) {
                printf("Allocate pGetPubKey failed\n");
                goto err;
            }
            memset(pGetPubKey, 0, iReadPubFileSize);
            ret = fread(pGetPubKey, sizeof(char), iReadPubFileSize, fpPubKey);
            if (ret == 0 || pGetPubKey == NULL) {
                printf("Read pub_key failed\n");
                goto err;
            }

            memcpy(ptKey->pubkey, pGetPubKey, iReadPubFileSize);

            if(EVP_PKEY_assign(pkey, EVP_PKEY_ED25519, ptKey) <= 0) {
                printf("EVP_PKEY_assign failed.\n");
                goto err;
            }
        } else {
            // mode == 7
            PEM_read_PUBKEY(fpPubKey, &pkey, NULL, NULL);

            if(pkey == NULL) {
                printf("pkey == NULL after PEM_read_PUBKEY.\n");
                goto err;
            }
        }

        if((pctx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
            printf("EVP_PKEY_CTX_new ERROR.\n");
            goto err;
        }

        // Load plain text
        if((fp = fopen(szPlainTextPath,"rb")) == NULL) {
            printf("Use the default message \"%s\"\n", tbsa);
            iInputFileDataSize = sizeof(tbsa);
            tbs = calloc(1, iInputFileDataSize);
            memcpy(tbs, tbsa, iInputFileDataSize);
        } else {
            fseek(fp, 0L, SEEK_END);
            if ((iInputFileDataSize = ftell(fp)) == -1) {
                printf("Read input file size error.\n ");
                goto err;
            } else {
                rewind(fp);
            }

            tbs = calloc(1, iInputFileDataSize);
            ret = fread(tbs, 1, iInputFileDataSize,fp);
            if (ret == 0) {
                printf("Read plain text fail\n");
            }

            fclose(fp);
        }

        if (e) {
            if((ret = EVP_PKEY_verify_init(pctx)) <= 0) {
                printf("EVP_PKEY_verify_init failed!(%d)\n", ret);
                goto err;
            }
            ret = EVP_PKEY_verify(pctx, pGetSign, sigLen, tbs, iInputFileDataSize);

        } else {
            if((mctx = EVP_MD_CTX_new()) == NULL) {
                printf("EVP_MD_CTX_new ERROR.\n");
                goto err;
            }

            if(EVP_DigestVerifyInit(mctx, NULL, NULL, NULL, pkey) < 1) {
                printf("EVP_DigestVerifyInit ERROR\n");
                goto err;
            }

            ret = EVP_DigestVerify(mctx, buf_out, outl, tbs, iInputFileDataSize);
        }

        if(ret == 1) {
            printf("EDDSA verify PASS.\n");
        } else if(ret == 0) {
            printf("EDDSA verify FAIL.\n");
        } else if (ret < 0) {
            printf("EDDSA verify ERROR.\n");
        }
    } else if(mode == MODE_X25519_KEYGEN) {
        privKeyLen = X25519_KEYLEN;
        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_X25519, e);
        pctx2 = EVP_PKEY_CTX_new_id(EVP_PKEY_X25519, e);

        if (EVP_PKEY_keygen_init(pctx) != 1) {
            printf("EVP_PKEY_keygen_init error.\n");
            goto err;
        }

        if (EVP_PKEY_keygen(pctx, &pkey) != 1) {
            printf("EVP_PKEY_keygen error.\n");
            goto err;
        }

        if (EVP_PKEY_keygen_init(pctx2) != 1) {
            printf("EVP_PKEY_keygen_init error.\n");
            goto err;
        }

        if (EVP_PKEY_keygen(pctx2, &pkey2) != 1) {
            printf("EVP_PKEY_keygen error.\n");
            goto err;
        }

        ptKey = (ED25519_KEY *)EVP_PKEY_get0(pkey);

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_X25519_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        fwrite(ptKey->privkey, sizeof(char), privKeyLen + 20, fpPrivKey);
        printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_X25519_PRIVKEY_FILE_NAME);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_X25519_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        fwrite(ptKey->pubkey, sizeof(char), privKeyLen, fpPubKey);
        printf("Public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_X25519_PUBKEY_FILE_NAME);
        fclose(fpPrivKey);
    } else if(mode == MODE_X25519_GENERATE_SHARE_SECRET) {
        ED25519_KEY *pX25519Key = NULL, *pX25519PeerKey = NULL;
        pkey = EVP_PKEY_new();
        pkey2 = EVP_PKEY_new();
        int iPrivateBlobFileSize = 0;
        int iPublicFileSize = 0;
        int iPublicFileSize2 = 0;

        // Load private key from file.
        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_X25519_PRIVKEY_FILE_NAME,"rb");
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
        }
        fclose(fpPrivKey);

        // Load public key from file.
        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_X25519_PUBKEY_FILE_NAME,"rb");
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
            goto err;
        }
        rewind(fpPubKey);

        pubkey = OPENSSL_malloc(sizeof(char) *(iPublicFileSize+1));
        if (pubkey) {
            memset(pubkey, 0, (iPublicFileSize+1));
            ret = fread(pubkey, sizeof(char), iPublicFileSize+1, fpPubKey);
            if (ret == 0) {
                printf("Read pub_key fail\n");
            }
        } else {
            printf("pubkey allocate failed.\n");
            goto err;
        }

        // Load peer public key from file.
        if(szPublicKeyPath2 == NULL) {
            fpPubKey2 = fopen (DEFAULT_X25519_PUBKEY_FILE_NAME_2,"rb");
        } else {
            fpPubKey2 = fopen (szPublicKeyPath2,"rb");
        }

        if(fpPubKey2 == NULL) {
            printf("Peer public key file is NOT available.\n ");
            goto err;
        }

        fseek(fpPubKey2, 0L, SEEK_END);
        if ((iPublicFileSize2 = ftell(fpPubKey2)) == -1) {
            printf("Read Peer Public Key file size error.\n ");
            goto err;
        }
        rewind(fpPubKey2);

        peerpubkey = OPENSSL_malloc(sizeof(char) *(iPublicFileSize2+1));
        if (peerpubkey) {
            memset(peerpubkey, 0, (iPublicFileSize2+1));
            ret = fread(peerpubkey, sizeof(char), (iPublicFileSize2+1), fpPubKey2);
            if (ret == 0) {
                printf("Read peer pub_key fail\n");
            }
        } else {
            printf("peerpubkey allocate failed.\n");
            goto err;
        }

        pX25519Key = (ED25519_KEY *)calloc(1, sizeof(ED25519_KEY));
        pX25519Key->privkey = privkeyblob;
        memcpy(pX25519Key->pubkey, pubkey, iPublicFileSize);

        pX25519PeerKey = (ED25519_KEY *)calloc(1, sizeof(ED25519_KEY));
        memcpy(pX25519PeerKey->pubkey, peerpubkey, iPublicFileSize2);

        EVP_PKEY_assign(pkey, EVP_PKEY_X25519, pX25519Key);
        EVP_PKEY_assign(pkey2, EVP_PKEY_X25519, pX25519PeerKey);

        if((pctx = EVP_PKEY_CTX_new(pkey, e)) == NULL) {
            printf("EVP_PKEY_CTX_new ERROR.\n");
            goto err;
        }

        // Gen shared secret
        if (EVP_PKEY_derive_init(pctx) != 1) {
            printf("EVP_PKEY_derive_init error.\n");
            goto err;
        }

        if (EVP_PKEY_derive_set_peer(pctx, pkey2) != 1) {
            printf("EVP_PKEY_derive_set_peer error. ret = %d\n", ret);
            goto err;
        }

        if (EVP_PKEY_derive(pctx, NULL, &dwSecretLen) != 1) {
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

        if (EVP_PKEY_derive(pctx, pSecret, &dwSecretLen) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(szSharedSecretPath == NULL) {
            fpX25519SSfile = fopen (DEFAULT_X25519_SHARED_SECRET_FILE_NAME,"wb");
        } else {
            fpX25519SSfile = fopen (szSharedSecretPath,"wb");
        }

        fwrite(pSecret, sizeof(char), dwSecretLen, fpX25519SSfile);
        printf("X25519 shared secret has been save to %s.\n", (szSharedSecretPath!=NULL)?szSharedSecretPath:DEFAULT_X25519_SHARED_SECRET_FILE_NAME);
        fclose(fpX25519SSfile);

        if(pX25519Key)
            free(pX25519Key);
    }
err:
    if (szPlainTextPath != NULL)
        free(szPlainTextPath);
    if(szPrivateKeyPath != NULL)
        free(szPrivateKeyPath);
    if (szEnginePath != NULL) {
        ENGINE_cleanup();
        free(szEnginePath);
    }

    if(tbs) {
        free(tbs);
        tbs = NULL;
    }

    if(ptKey) {
        if(ptKey->privkey) {
            free(ptKey->privkey);
            ptKey->privkey = NULL;
        }
        free(ptKey);
        ptKey = NULL;
    }

    if(fpPubKey) {
        fclose(fpPubKey);
    }

    if(fpPubKey2) {
        fclose(fpPubKey2);
    }

    //https://github.com/openssl/openssl/issues/7037
    //EVP_PKEY_CTX_free will also free pkey so no need to free pkey again.
    //EVP_PKEY_free(pkey);
    if(pctx != NULL)
        EVP_PKEY_CTX_free(pctx);

    if(pctx2 != NULL)
        EVP_PKEY_CTX_free(pctx2);

    EVP_MD_CTX_free(mctx);

    if(buf_out != NULL)
        OPENSSL_clear_free((char *)buf_out, outl);

    return 0;
}
