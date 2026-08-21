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


#include <openssl/crypto.h>
#include <openssl/engine.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h> 

#define DEFAULT_PRIVKEY_FILE_NAME	        "rsa_private_key.txt"
#define DEFAULT_PUBKEY_FILE_NAME	        "rsa_public_key.txt"
#define DEFAULT_INPUT_FILE_NAME	        "rsa_input.txt"
#define DEFAULT_OUTPUT_FILE_NAME	        "rsa_output.txt"
#define DEFAULT_SIGNATURE_FILE_NAME    "rsa_signature.txt"

#define MODE_RSA_KEYGEN                     1
#define MODE_RSA_ENCRYPT                   2
#define MODE_RSA_SIGN                       3

#define PADDING_PKCS1V15                     1
#define PADDING_PSS                     2
#define PADDING_OAEP                     3

void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m 1. Generate RSA private/public key and write into files.(Only for no engine)\n");
    printf("   2. Read private/public key from files and do RSA encrypt/decrypt.\n");
    printf("   3. Read private/public key from files and do RSA sign/verify.\n");
    printf("-b RSA key size (bits)  0:1024 , 1:2048 , 2:3072 (Only available in mode 1)\n");
    printf("-p padding mode. 1: pkcs1v15(for mode 2)  2: PSS(for mode 3)   3: OAEP (for mode 2)\n");
    printf("-h hash bits when doing sign/verify. (available for 1, 160, 224, 256, 384, 512, default=256) \n");
    printf("-d 1: Do RSA encryption(mode 2)/sign(mode 3)  0:Do RSA decryption(mode 2)/verify(mode 3) \n");
    printf("-k private_key_file (Using default path if not setting)\n");
    printf("-K public_key_file (Using default path if not setting)\n");
    printf("-s signature file (Using default path if not setting; only available in mode 3)\n");
    printf("-i Input file (Using default path if not setting; available in mode 2, 3) \n");
    printf("-o Output file (only available in mode 2)\n");
    printf("-e engine.so_path \n");
}

int main(int argc, char **argv)
{
    const EVP_MD *pMd = NULL;
    EVP_MD_CTX *pMdCtx = NULL;
    EVP_PKEY_CTX *pctx = NULL;
    EVP_PKEY *pKey = NULL;
    size_t dwOutputTextSize = 0, dwSignatureLen = 0;
    unsigned char *pInputText = NULL, *pOutputText = NULL, *pSignature = NULL;
    FILE    *fpInput = NULL, *fpOutput = NULL, *fpPrivKey = NULL, *fpPubKey = NULL, *fpSign = NULL;
    char *szPrivateKeyPath = NULL, *szPublicKeyPath = NULL;
    char  *szInputTextPath = NULL, *szOutputTextPath = NULL, *szEnginePath = NULL, *szSignaturePath = NULL;
    int     iEncrypt = 1;
    int     iInputFileDataSize = 0;
    int     mode = 0;
    int     iBitSize = 0;
    int     iPaddingMode = 1;
    int     iHashBits = 256;
    int     ret = 0;
    int     ch;
    ENGINE  *eng = NULL;

    while ((ch = getopt(argc, argv, "m:b:p:d:i:o:k:K:s:e:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 'b':
                iBitSize = atoi(optarg);
                break;
            case 'p':
                iPaddingMode = atoi(optarg);
                break;
            case 'd':
                iEncrypt = atoi(optarg);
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
            case 's':
                szSignaturePath = strdup(optarg);
                break;
            case 'e':
		 szEnginePath = strdup(optarg);
               break;
            case 'h':
               iHashBits = atoi(optarg);
		 break;
            default:
                help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (szEnginePath != NULL) {

        //==== Adding the following to use the SecretSkin engine ====
        ENGINE_load_dynamic();
        if ((eng=ENGINE_by_id("dynamic")) == NULL) {
            fprintf(stderr, "Error finding specified ENGINE\n");
            exit(EXIT_FAILURE);
        } else {
            if (!ENGINE_ctrl_cmd_string(eng, "SO_PATH", szEnginePath, 0) ||
                !ENGINE_ctrl_cmd_string(eng, "LOAD", NULL, 0)) {
                fprintf(stderr, "Error dynamic loading SecretSkin ENGINE\n");
                ENGINE_free(eng);
                eng = NULL;
                exit(EXIT_FAILURE);
            } else if (!ENGINE_set_default(eng, ENGINE_METHOD_ALL)) {
                fprintf(stderr, "Error using ENGINE\n");
                exit(EXIT_FAILURE);
            }
            ENGINE_free(eng); // for ENGINE_by_id
        }
        //=======================================================
    }

    //pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, NULL);

    switch (iHashBits)
    {
        case 1:
        case 160:
            pMd = EVP_sha1();
            break;
        case 224:
            pMd = EVP_sha224();
            break;
        case 256:
            pMd = EVP_sha256();
            break;
        case 384:
            pMd = EVP_sha384();
            break;
        case 512:
            pMd = EVP_sha512();
            break;
        default:
            printf("%s : Hash bits setting error, using default hash bits 256 \n", __FILE__);
            pMd = EVP_sha256();
            break;
    }

    if(mode == MODE_RSA_KEYGEN) {
        if(eng) {
            printf("%s : Not support key generate mode with EIP-130 engine.\n ", __FILE__);
            goto err;
        }

        if(iBitSize != 1024 && iBitSize != 2048 && iBitSize != 3072) {
            printf("%s : Bit Size error. Must be 1024 or 2048 or 3072.\n ", __FILE__);
            goto err;
        }

        pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, NULL);

        if(EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("%s : EVP_PKEY_keygen_init failed.\n", __FILE__);
        }

        if(EVP_PKEY_CTX_set_rsa_keygen_bits(pctx, iBitSize) <= 0) {
            printf("%s : EVP_PKEY_CTX_set_rsa_keygen_bits failed.\n", __FILE__);
        }

        if(EVP_PKEY_keygen(pctx, &pKey) <= 0) {
            printf("%s : EVP_PKEY_keygen failed.\n", __FILE__);
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        if(PEM_write_PrivateKey(fpPrivKey, pKey, NULL, NULL, 0, NULL, NULL) <= 0) {
            printf("%s : PEM_write_PrivateKey failed", __FILE__);
            goto err;
        } else {
            printf("Private key blob has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEY_FILE_NAME);
        }

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        if(PEM_write_PUBKEY(fpPubKey, pKey) <= 0) {
            printf("%s : PEM_write_PUBKEY failed", __FILE__);
            goto err;
        } else {
            printf("Public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
        }
    } else if (mode == MODE_RSA_ENCRYPT) {
        int Padding = 0;
        if(iPaddingMode == PADDING_PKCS1V15) {
            Padding = RSA_PKCS1_PADDING;
        } else if (iPaddingMode == PADDING_OAEP) {
            Padding = RSA_PKCS1_OAEP_PADDING;
        } else {
            printf("%s : Padding mode setting failed. Must be pkcs1v15 or oaep when doing encryption.\n", __FILE__);
            goto err;
        }

        // Load plain text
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

        pInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pInputText) {
            memset(pInputText, 0, (iInputFileDataSize+1));
            ret = fread(pInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pInputText fail.\n");
                goto err;
            }
        } else {
            printf("Allocate pInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if(iEncrypt == 1) {
            //iEncrypt == 1, do encryption, loading public key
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
        } else {
            //iEncrypt == 0, do decryption, loading private key
             if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
            } else {
                fpPrivKey = fopen (szPrivateKeyPath,"rb");
            }

            if(fpPrivKey == NULL) {
                printf("Private key file is NOT available.\n ");
                goto err;
            }

            if ((pKey = PEM_read_PrivateKey(fpPrivKey, NULL, NULL, NULL)) == NULL) {
                printf("Error PEM_read_PrivateKey\n");
                goto err;
            }
        }

        pctx = EVP_PKEY_CTX_new(pKey, NULL);

        if(iEncrypt == 1) {
            if(Padding == RSA_PKCS1_PADDING) {
                if(iInputFileDataSize > EVP_PKEY_size(pKey)-11) {
                    printf("%s : Plaintext size is exceed size limitation! (Must less than %d)\n", __FILE__, EVP_PKEY_size(pKey)-11);
                }
            } else if (Padding == RSA_PKCS1_OAEP_PADDING) {
                if(iInputFileDataSize > EVP_PKEY_size(pKey)-2*EVP_MD_size(pMd)-2) {
                    printf("%s : Plaintext size is exceed size limitation! (Must less than %d)\n", __FILE__, EVP_PKEY_size(pKey)-2*32/*SHA-256 in bytes*/-2);
                }
            }

            if(EVP_PKEY_encrypt_init(pctx) <= 0) {
                printf("EVP_PKEY_encrypt_init failed.\n");
                goto err;
            }

            if(EVP_PKEY_CTX_set_rsa_padding(pctx, Padding) <= 0) {
                printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                goto err;
            }
/*
            if(EVP_PKEY_CTX_set_signature_md(pctx, pMd) <= 0) {
                printf("EVP_PKEY_CTX_set_signature_md failed.\n");
                goto err;
            }
*/

            if(EVP_PKEY_encrypt(pctx, NULL, &dwOutputTextSize, pInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_encrypt get needed size failed.\n");
                goto err;
            }

            pOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

            if(EVP_PKEY_encrypt(pctx, pOutputText, &dwOutputTextSize, pInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_encrypt failed.\n");
                goto err;
            }

        } else {
            if(EVP_PKEY_decrypt_init(pctx) <= 0) {
                printf("EVP_PKEY_encrypt_init failed.\n");
                goto err;
            }

            if(EVP_PKEY_CTX_set_rsa_padding(pctx, Padding) <= 0) {
                printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                goto err;
            }
/*
            if(EVP_PKEY_CTX_set_signature_md(pctx, pMd) <= 0) {
                printf("EVP_PKEY_CTX_set_signature_md failed.\n");
                goto err;
            }
*/
            if(EVP_PKEY_decrypt(pctx, NULL, &dwOutputTextSize, pInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_decrypt get needed size failed.\n");
                goto err;
            }

            pOutputText = (unsigned char*)calloc(1, dwOutputTextSize);

            if(EVP_PKEY_decrypt(pctx, pOutputText, &dwOutputTextSize, pInputText, iInputFileDataSize) <= 0) {
                printf("EVP_PKEY_decrypt failed.\n");
                goto err;
            }
        }

        // Write generated cipher text into file.
        if(szOutputTextPath == NULL) {
            fpOutput = fopen (DEFAULT_OUTPUT_FILE_NAME,"wb");
        } else {
            fpOutput = fopen (szOutputTextPath,"wb");
        }
        fwrite(pOutputText, sizeof(char), dwOutputTextSize, fpOutput);
        if(iEncrypt == 1) {
            printf("RSA encrypted data has been save to %s.\n", (szOutputTextPath!=NULL)?szOutputTextPath:DEFAULT_OUTPUT_FILE_NAME);
        } else {
            printf("RSA decrypted data has been save to %s.\n", (szOutputTextPath!=NULL)?szOutputTextPath:DEFAULT_OUTPUT_FILE_NAME);
        }
        fclose(fpOutput);
    } else if (mode == MODE_RSA_SIGN) {
        if(iPaddingMode != PADDING_PSS) {
            printf("%s : Padding mode setting failed. Must be PSS for sign/verify.\n", __FILE__);
            goto err;
        }

        // Load plain text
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

        pInputText = OPENSSL_malloc(sizeof(char) * (iInputFileDataSize+1));
        if (pInputText) {
            memset(pInputText, 0, (iInputFileDataSize+1));
            ret = fread(pInputText, sizeof(char), (iInputFileDataSize+1), fpInput);
            if (ret == 0) {
                printf("Read pInputText fail.\n");
                goto err;
            }
        } else {
            printf("Allocate pInputText failed !\n");
            goto err;
        }
        fclose(fpInput);

        if(iEncrypt == 1) {
            //iEncrypt == 1, do sign, loading private key
             if(szPrivateKeyPath == NULL) {
                fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
            } else {
                fpPrivKey = fopen (szPrivateKeyPath,"rb");
            }

            if(fpPrivKey == NULL) {
                printf("Private key file is NOT available.\n ");
                goto err;
            }

            if ((pKey = PEM_read_PrivateKey(fpPrivKey, NULL, NULL, NULL)) == NULL) {
                printf("Error PEM_read_PrivateKey\n");
                goto err;
            }
        } else {
            //iEncrypt == 0, do verify, loading public key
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
        }

        pctx = EVP_PKEY_CTX_new(pKey, NULL);

        if(iEncrypt == 1) {
            //iEncrypt == 1, do sign
            if(eng) {

                if(EVP_PKEY_sign_init(pctx) <= 0) {
                    printf("EVP_PKEY_sign_init failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_rsa_padding(pctx, RSA_PKCS1_PSS_PADDING) <= 0) {
                    printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_signature_md(pctx, pMd) <= 0) {
                    printf("EVP_PKEY_CTX_set_signature_md failed.\n");
                    goto err;
                }

                if(EVP_PKEY_sign(pctx, NULL, &dwSignatureLen, pInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_sign get needed size failed.\n");
                    goto err;
                }

                pSignature = (unsigned char*)calloc(1, dwSignatureLen);

                if(EVP_PKEY_sign(pctx, pSignature, &dwSignatureLen, pInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_sign failed. \n");
                    goto err;
                }
            } else {
                pMdCtx = EVP_MD_CTX_new();

                if(pMdCtx == NULL) {
                    printf("EVP_MD_CTX_new failed.\n");
                    goto err;
                }

                //EVP_MD_CTX_set_pkey_ctx(pMdCtx, pctx);

                if(EVP_DigestSignInit(pMdCtx, NULL, pMd, NULL, pKey) <= 0) {
                    printf("EVP_DigestSignInit  failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_rsa_padding(EVP_MD_CTX_pkey_ctx(pMdCtx), RSA_PKCS1_PSS_PADDING) <= 0) {
                    printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                    goto err;
                }

                if(EVP_DigestSignUpdate(pMdCtx , pInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_DigestSignUpdate failed.\n");
                    goto err;
                }

                if(EVP_DigestSignFinal(pMdCtx , NULL, &dwSignatureLen) <= 0) {
                    printf("EVP_DigestSignFinal get needed size failed.\n");
                    goto err;
                }

                pSignature = (unsigned char*)calloc(1, dwSignatureLen);

                if(EVP_DigestSignFinal(pMdCtx , pSignature, &dwSignatureLen) <= 0) {
                    printf("EVP_DigestSignFinal failed.\n");
                    goto err;
                }
            }

            if(szSignaturePath == NULL) {
                fpSign = fopen (DEFAULT_SIGNATURE_FILE_NAME,"wb");
            } else {
                fpSign = fopen (szSignaturePath,"wb");
            }

            fwrite(pSignature, sizeof(char), dwSignatureLen, fpSign);
            printf("Signature has been save to %s.\n", (szSignaturePath!=NULL)?szSignaturePath:DEFAULT_SIGNATURE_FILE_NAME);
            fclose(fpSign);
        } else {
            //iEncrypt == 0, do verify
            int ret = 0;
            int iSignatureFileDataSize = 0;

            // Read signature file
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

            // do verify
            if(eng){
                if(EVP_PKEY_verify_init(pctx) <= 0) {
                    printf("EVP_PKEY_verify_init failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_rsa_padding(pctx, RSA_PKCS1_PSS_PADDING) <= 0) {
                    printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_signature_md(pctx, pMd) <= 0) {
                    printf("EVP_PKEY_CTX_set_signature_md failed.\n");
                    goto err;
                }

                //TODO: Known issue: Verify failed when sign by SW and verify by HW.
                if(EVP_PKEY_verify(pctx, pSignature, dwSignatureLen, pInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_PKEY_verify failed.\n");
                    goto err;
                }
            } else {
                pMdCtx = EVP_MD_CTX_new();

                if(pMdCtx == NULL) {
                    printf("EVP_MD_CTX_new failed.\n");
                    goto err;
                }

                if(EVP_DigestVerifyInit(pMdCtx, NULL, pMd, NULL, pKey) <= 0) {
                    printf("EVP_DigestVerifyInit  failed.\n");
                    goto err;
                }

                if(EVP_PKEY_CTX_set_rsa_padding(EVP_MD_CTX_pkey_ctx(pMdCtx), RSA_PKCS1_PSS_PADDING) <= 0) {
                    printf("EVP_PKEY_CTX_set_rsa_padding failed.\n");
                    goto err;
                }

                if(EVP_DigestVerifyUpdate(pMdCtx , pInputText, iInputFileDataSize) <= 0) {
                    printf("EVP_DigestVerifyUpdate failed.\n");
                    goto err;
                }

                if((ret = EVP_DigestVerifyFinal(pMdCtx , pSignature, dwSignatureLen)) <= 0) {
                    printf("EVP_DigestVerifyFinal : Varify failed.(%d)\n", ret);
                } else {
                    printf("EVP_DigestVerifyFinal : Verify success.(%d)\n", ret);
                }
            }
        }
    } else {
        printf("Mode setting error. Must be 1~3.\n");
        goto err;
    }

err:
//    if(pctx != NULL) {
//        EVP_PKEY_CTX_free(pctx);
//    }

//    if(pMdCtx != NULL) {
//        EVP_MD_CTX_free(pMdCtx);
//    }

    if(fpPrivKey)
        fclose(fpPrivKey);
    if(fpPubKey)
        fclose(fpPubKey);

    if(pInputText)
        OPENSSL_free(pInputText);
    if(pOutputText)
        free(pOutputText);
    if(pSignature)
        OPENSSL_free(pSignature);

    if(szPrivateKeyPath)
        free(szPrivateKeyPath);

    if(szPublicKeyPath)
        free(szPublicKeyPath);

    if(szInputTextPath)
        free(szInputTextPath);

    if(szOutputTextPath)
        free(szOutputTextPath);

    if(szSignaturePath)
        free(szSignaturePath);

    if (szEnginePath != NULL) {
        ENGINE_cleanup();
        free(szEnginePath);
    }

    return 0;
}
