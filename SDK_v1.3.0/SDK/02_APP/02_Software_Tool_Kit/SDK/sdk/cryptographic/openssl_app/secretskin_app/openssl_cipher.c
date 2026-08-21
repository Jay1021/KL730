/*
 *******************************************************************************
 *  Copyright (c) 2010-2023 VATICS(KNERON) Inc. All rights reserved.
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

#define BUFF_SZ             16*1024
#define AEAD_BUFF_SZ         1024*1024*1
#define TAG_SZ              16
#define DYNAMIC_IV_SZ       16

#define  GCM_NO_RANDOM_IV     // Turn on/off this define as the same name as the one in data_crypto_eip130.h simultaneously.

const EVP_CIPHER *get_evp_cipher(const char *szCipher, const char *szMode);

/*
AES wrap mode
KEK 128bits -> plain text 128bits -> cipher text 192bits.
KEK 192bits -> plain text 128bits -> cipher text 192bits.
KEK 192bits -> plain text 192bits -> cipher text 256bits.
KEK 256bits -> plain text 128bits -> cipher text 192bits.
KEK 256bits -> plain text 192bits -> cipher text 256bits.
KEK 256bits -> plain text 256bits -> cipher text 320bits.

*/
void help(char* app)
{
	printf("Usage: %s -d (1:enc 0:dec) -i input_file -o output_file -k key_file -v iv_file -s aad_file -a algo -m mode -b buff_sz -e engine.so_path\n", app);
	printf("ex: ./openssl_cipher -d 1 -i in.txt -o out.txt -k key -v iv -a aes-128 -m cbc -e lib/libSecretSkin.so.1.0.0.0\n\n");
	printf("Algo support: des, des-ede2, des-ede3, aes-128, aes-192, aes-256, aria-128, aria-192, aria-256, chacha, sm4\n");
	printf("DES support mode: ecb, cbc, ctr\n");
	printf("AES support mode: ecb, cbc, ctr, ccm, gcm, xts(aes-128/aes-256), wrap\n");
	//printf("ARIA support mode: ecb, cbc, ctr, ccm, gcm\n");
	printf("CHACHA support mode: chacha20, poly1305\n");
	printf("SM4 support mode: ecb, cbc, ctr\n");
    printf("\n");
    printf("Note: buff_sz CANNOT be larger than 1024 while using software decryption.\n");
}

int main(int argc, char **argv)
{
    EVP_CIPHER_CTX      *ctx = NULL;
    const EVP_CIPHER    *cipher;

    int                 ReadNo = 0, CryptNo = 0;
    FILE                *fpIn = NULL, *fpOut = NULL;
    FILE                *fpKey = NULL, *fpIV = NULL;
    FILE                *fpAad = NULL;
    FILE                *fpCcmTag = NULL;
    FILE                *fpGcmTag = NULL;
    FILE                *fpCpTag = NULL;
#ifndef  GCM_NO_RANDOM_IV
    FILE                *fpDynamivIV = NULL;
#endif
    unsigned char       key[EVP_MAX_KEY_LENGTH] = {0};
    unsigned char       iv[EVP_MAX_IV_LENGTH] = {0};

    unsigned char       *bufIn = NULL;
    unsigned char       *bufOut = NULL;
    unsigned char       bufCcmTag[TAG_SZ];
    unsigned char       bufGcmTag[TAG_SZ];
    unsigned char       bufCpTag[TAG_SZ];
#ifndef  GCM_NO_RANDOM_IV
    unsigned char       bufGcmDynamicIV[TAG_SZ];
#endif
    unsigned int        buff_sz = BUFF_SZ;
    int                 iEncrypt = 1;
    int                 iCcmGcmMode;
    int                 iInputFileDataSize = 0;
    int                 iPadding = 1;
    int                 ch;
    char                *inPath= NULL,*outPath = NULL,*keyPath = NULL,*ivPath = NULL, *aadPath = NULL, *algo = NULL,*mode = NULL,*szEnginePath = NULL;
    ENGINE              *e = NULL;

    while ((ch = getopt(argc, argv, "d:i:o:k:v:s:a:m:p:b:e:")) != -1) {
        switch(ch) {
            case 'd':
                iEncrypt = atoi(optarg);
                break;
            case 'i':
                inPath = strdup(optarg);
                break;
            case 'o':
                outPath = strdup(optarg);
                break;
            case 'k':
                keyPath = strdup(optarg);
                break;
            case 'v':
                ivPath = strdup(optarg);
                break;
            case 's':
                aadPath = strdup(optarg);
                break;
            case 'a':
                algo = strdup(optarg);
                break;
            case 'm':
                mode = strdup(optarg);
                break;
            case 'p':
                iPadding= atoi(optarg);
                break;
            case 'b':
                buff_sz = atoi(optarg);
                break;
            case 'e':
                szEnginePath = strdup(optarg);
                break;
            default:
                help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (inPath == NULL || outPath == NULL || keyPath == NULL || (ivPath == NULL && !(!strcmp(mode, "ecb") || !strcmp(mode, "wrap")))
        || algo == NULL || mode == NULL) {
        help(argv[0]);
        exit(EXIT_FAILURE);
    }

    printf("Cipher: %s\nInput file: %s\nOutput file: %s\nKey: %s\nIV: %s\nAlgorithm: %s\nMode: %s\nEngine: %s\n",iEncrypt?"enc":"dec",inPath,outPath,keyPath,ivPath,algo,mode,szEnginePath == NULL?"NULL":szEnginePath);

    // Cipher algorithm and operation mode setting
    if ((cipher = get_evp_cipher(algo, mode)) == NULL) {
        goto end;
    }

    if (strcasecmp(mode, "ccm") == 0) {
        iCcmGcmMode = 1;
        // Generate tag file ccmTag.enc
        // Encrypted for saving tag, decrypted for reading tag.
        if(iEncrypt == 1) {
            if ((fpCcmTag= fopen("ccmTag.enc","wb")) == NULL) {
                fprintf(stderr, "open output_file ccmTag.enc failed!\n");
                goto end;
            }
        } else {
            if ((fpCcmTag= fopen("ccmTag.enc","rb")) == NULL) {
                fprintf(stderr, "open output_file ccmTag.enc failed!\n");
                goto end;
            }
        }
    } else if (strcasecmp(mode, "gcm") == 0) {
        iCcmGcmMode = 2;
        // Generate tag file gcmTag.enc
        // Encrypted for saving tag, decrypted for reading tag.
        if(iEncrypt == 1) {
            if ((fpGcmTag= fopen("gcmTag.enc","wb")) == NULL) {
                fprintf(stderr, "open output_file gcmTag.enc failed!\n");
                goto end;
            }
        } else {
            if ((fpGcmTag= fopen("gcmTag.enc","rb")) == NULL) {
                fprintf(stderr, "open output_file gcmTag.enc failed!\n");
                goto end;
            }
        }
    } else if ((strcasecmp(algo, "chacha") == 0) && (strcasecmp(mode, "poly1305") == 0)) {
        iCcmGcmMode = 3;
        // Generate tag file cpTag.enc
        // Encrypted for saving tag, decrypted for reading tag.
        if(iEncrypt == 1) {
            if ((fpCpTag= fopen("cpTag.enc","wb")) == NULL) {
                fprintf(stderr, "open output_file cpTag.enc failed!\n");
                goto end;
            }
        } else {
            if ((fpCpTag= fopen("cpTag.enc","rb")) == NULL) {
                fprintf(stderr, "open output_file cpTag.enc failed!\n");
                goto end;
            }
        }
    } else {
        iCcmGcmMode = 0;
    }

    // Key Setting
    if ((fpKey = fopen(keyPath,"rb")) == NULL) {
        fprintf(stderr, "open key_file %s failed!\n", keyPath);
        goto end;
    }
    ReadNo = fread(key, 1, EVP_MAX_KEY_LENGTH, fpKey);
    if (ReadNo == 0) {
        printf("Read key fail!\n");
    }
    fclose(fpKey);
    fpKey = NULL;

    // Iv Setting
#ifdef  GCM_NO_RANDOM_IV
    if(!(!strcmp(mode, "ecb") || !strcmp(mode, "wrap")))
#else
    if(!(!strcmp(mode, "ecb") || !strcmp(mode, "wrap") || (!strcmp(mode, "gcm") && iEncrypt)))
#endif
    {
        if ((fpIV = fopen(ivPath,"rb")) == NULL) {
            fprintf(stderr, "open iv_file %s failed!\n", ivPath);
            goto end;
        }
        ReadNo = fread(iv, 1, EVP_MAX_IV_LENGTH, fpIV);
        if (ReadNo == 0) {
            printf("Read IV fail!\n");
        }
        fclose(fpIV);
        fpIV = NULL;
    }

    // Open the input file
    if ((fpIn = fopen(inPath,"rb")) == NULL) {
        fprintf(stderr, "open input_file %s failed!\n", inPath);
        fpIn = NULL;
        goto end;
    }

    // Open the output file
    if ((fpOut = fopen(outPath,"wb")) == NULL) {
        fprintf(stderr, "open output_file %s failed!\n", outPath);
        goto end;
    }

    //OpenSSL_add_all_algorithms();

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
    } else {
        buff_sz = 1024;
    }

    ctx = EVP_CIPHER_CTX_new();

    if(iCcmGcmMode == 1) { // CCM mode Init
        EVP_CipherInit_ex(ctx, cipher, NULL, NULL, NULL, iEncrypt);
        // CCM support the lengths of nonce(iv) between 7 to 13, but according to the argument arrangement of this AP, we fixed the nonce(iv) length to 7 at present
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, 7, NULL);
    } else if (iCcmGcmMode == 2) { // GCM mode Init
        EVP_CipherInit_ex(ctx, cipher, NULL, NULL, NULL, iEncrypt);
        if(iEncrypt == 0) {
            EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, 12, NULL);
        }
    } else if (strcasecmp(mode, "wrap") == 0) {
		EVP_CIPHER_CTX_set_flags(ctx, EVP_CIPHER_CTX_FLAG_WRAP_ALLOW);
		EVP_CipherInit_ex(ctx, cipher, NULL, key, NULL, iEncrypt);
    } else {
        if(iCcmGcmMode == 0) {
            EVP_CipherInit_ex(ctx, cipher, NULL, key, iv, iEncrypt);
        }
        if(iCcmGcmMode == 3) {
            unsigned char       ivChacha[12] = {0};
            memcpy(ivChacha, iv, 12);
            EVP_CipherInit_ex(ctx, cipher, NULL, key, ivChacha, iEncrypt);
        }
        EVP_CIPHER_CTX_set_padding(ctx, iPadding);
    }

    if((iCcmGcmMode > 0) || (!strcmp(mode, "xts"))) {
        fseek(fpIn, 0L, SEEK_END);
        if ((iInputFileDataSize = ftell(fpIn)) == -1) {
            printf("Read input file size error.\n ");
            goto end;
        } else {
            rewind(fpIn);
        }
    }

    if (iCcmGcmMode == 1) { // CCM mode Cipher Update
        int result = 1;

        if(iInputFileDataSize > AEAD_BUFF_SZ) {
            printf("This cipher algorithm only support input size less than 1M, exceed the size that EIP-130 can handle. (%d bytes)\n", iInputFileDataSize);
            printf("The encrypt/decrypt data may not be correct.\n");
            goto end;
        }

        if(iInputFileDataSize > 0) {
            iInputFileDataSize = (iInputFileDataSize + (64-1)) & (~(64-1)); // Adding buffer for padding.

            if((bufIn = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Input buffer allocate error.\n");
            }
            if((bufOut = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Output buffer allocate error.\n");
            }
        } else {
            bufIn = bufOut = NULL;
        }

        if((bufIn != NULL) && (bufOut != NULL)) {
            while((ReadNo = fread(bufIn, 1, iInputFileDataSize, fpIn)) > 0) {
                if(iEncrypt == 1) {
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, TAG_SZ, NULL);
                } else {
                    int iReadNoCcmTag = 0;
                    iReadNoCcmTag = fread(bufCcmTag, 1, TAG_SZ, fpCcmTag);
                    if (iReadNoCcmTag == 0) {
                        printf("Read CCM tag fail!\n");
                    }
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, TAG_SZ, (void *)bufCcmTag);
                }
                EVP_CipherInit_ex(ctx, NULL, NULL, key, iv, iEncrypt);
                EVP_CipherUpdate(ctx, NULL, &CryptNo, NULL, ReadNo);

                // Assign AAD data.
                if ((fpAad = fopen(aadPath,"rb")) != NULL) {
                    int iAadFileDataSize = 0;
                    unsigned char* pAadData;
                    int ret = -1;
                    fseek(fpAad, 0L, SEEK_END);
                    if ((iAadFileDataSize = ftell(fpAad)) == -1) {
                        printf("Read AAD file size error.\n ");
                        fclose(fpAad);
                        fpAad = NULL;
                    } else {
                        rewind(fpAad);

                        pAadData = OPENSSL_malloc(sizeof(char) * (iAadFileDataSize+1));
                        if(pAadData == NULL) {
                            printf("Allocate pAadData failed.\n");
                            goto end;
                        }
                        memset(pAadData, 0, (iAadFileDataSize+1));
                        ret = fread(pAadData, sizeof(char), (iAadFileDataSize+1), fpAad);
                        if (ret == 0) {
                            printf("Read AAD file fail\n");
                        }
                        EVP_CipherUpdate(ctx, NULL, &CryptNo, pAadData, iAadFileDataSize);
                        fprintf(stderr, "Indicated AAD data and using it.\n");
                        fclose(fpAad);
                        fpAad = NULL;
                        OPENSSL_free(pAadData);
                    }
                } else {
                    fprintf(stderr, "No AAD content indicated, ignore AAD.\n");
                }

                int rv = EVP_CipherUpdate(ctx, bufOut, &CryptNo, bufIn, ReadNo);

                if(iEncrypt == 1) {
                    if (rv <= 0) {
                        printf("Error: Cipher text NOT available.\n");
                        result = 0;
                    }
                } else {
                    if (rv <= 0) {
                        printf("Error: Plain text NOT available: tag verify failed.\n");
                        result = 0;
                    }
                }

                fwrite(bufOut, 1, CryptNo, fpOut);
                if(iEncrypt == 1) {
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, TAG_SZ, bufCcmTag);
                    fwrite(bufCcmTag, 1, TAG_SZ, fpCcmTag);
                }
            }
            if(result == 1) {
                printf("CCM cipher text generated successfully.\n");
            }
            fflush(fpCcmTag);
            fclose(fpCcmTag);
            EVP_CipherFinal_ex(ctx, bufOut, &CryptNo);
            fwrite(bufOut, 1, CryptNo, fpOut);
        }
    } else if (iCcmGcmMode == 2) { // GCM mode Cipher Update
        int result = 1;

        if(iInputFileDataSize > AEAD_BUFF_SZ) {
            printf("This cipher algorithm only support input size less than 1M, exceed the size that EIP-130 can handle. (%d bytes)\n", iInputFileDataSize);
            printf("The encrypt/decrypt data may not be correct.\n");
            goto end;
        }

        if(iInputFileDataSize > 0) {
            //iInputFileDataSize = (iInputFileDataSize + (64-1)) & (~(64-1)); // Adding buffer for padding.

            if((bufIn = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Input buffer allocate error.\n");
            }
            if((bufOut = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Output buffer allocate error.\n");
            }
        } else {
            bufIn = bufOut = NULL;
        }

        if((bufIn != NULL) && (bufOut != NULL)) {
            while((ReadNo = fread(bufIn, 1, iInputFileDataSize, fpIn)) > 0) {
                if(iEncrypt == 0) {
                    int iReadNoGcmTag = 0;
                    iReadNoGcmTag = fread(bufGcmTag, 1, TAG_SZ, fpGcmTag);
                    if (iReadNoGcmTag == 0) {
                        printf("Read GCM tag fail!\n");
                    }
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, TAG_SZ, (void *)bufGcmTag);
                }
#ifdef  GCM_NO_RANDOM_IV
                    EVP_CipherInit_ex(ctx, NULL, NULL, key, iv, iEncrypt);
#else
                    EVP_CipherInit_ex(ctx, NULL, NULL, key, NULL, iEncrypt);
#endif

                // Assign AAD data.
                if ((fpAad = fopen(aadPath,"rb")) != NULL) {
                    int iAadFileDataSize = 0;
                    unsigned char* pAadData;
                    int ret = -1;
                    fseek(fpAad, 0L, SEEK_END);
                    if ((iAadFileDataSize = ftell(fpAad)) == -1) {
                        printf("Read AAD file size error.\n ");
                        fclose(fpAad);
                        fpAad = NULL;
                    } else {
                        rewind(fpAad);

                        pAadData = OPENSSL_malloc(sizeof(char) * (iAadFileDataSize+1));
                        if(pAadData == NULL) {
                            printf("Allocate pAadData failed.\n");
                            goto end;
                        }
                        memset(pAadData, 0, (iAadFileDataSize+1));
                        ret = fread(pAadData, sizeof(char), (iAadFileDataSize+1), fpAad);
                        if (ret == 0) {
                            printf("Read AAD file fail\n");
                        }
                        EVP_CipherUpdate(ctx, NULL, &CryptNo, pAadData, iAadFileDataSize);
                        fprintf(stderr, "Indicated AAD data and using it.\n");
                        fclose(fpAad);
                        fpAad = NULL;
                        OPENSSL_free(pAadData);
                    }
                } else {
                    fprintf(stderr, "No AAD content indicated, ignore AAD.\n");
                }

                int rv = EVP_CipherUpdate(ctx, bufOut, &CryptNo, bufIn, ReadNo);

                if(iEncrypt == 1) {
                    if (rv <= 0) {
                        printf("Error: Cipher text NOT available.\n");
                        result = 0;
                    }
                } else {
                    if (rv <= 0) {
                        printf("Error: Plain text NOT available: tag verify failed.\n");
                        result = 0;
                    }
                }

                fwrite(bufOut, 1, CryptNo, fpOut);
                EVP_CipherFinal_ex(ctx, bufOut, &CryptNo);
                fwrite(bufOut, 1, CryptNo, fpOut);
                if(iEncrypt == 1) {
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, TAG_SZ, bufGcmTag);
                    fwrite(bufGcmTag, 1, TAG_SZ, fpGcmTag);
#ifndef GCM_NO_RANDOM_IV
                    if ((fpDynamivIV = fopen(ivPath,"wb")) != NULL) {
                        EVP_CIPHER_CTX_ctrl(ctx, 0x100, DYNAMIC_IV_SZ, bufGcmDynamicIV);
                        fwrite(bufGcmDynamicIV, 1, DYNAMIC_IV_SZ, fpDynamivIV);
                        fflush(fpDynamivIV);
                        fclose(fpDynamivIV);
                    }
#endif
                }
            }
            if(result == 1) {
                printf("GCM cipher text generated successfully.\n");
            }
            fflush(fpGcmTag);
            fclose(fpGcmTag);
        }
    } else if (iCcmGcmMode == 3) {
        int result = 1;

        if(iInputFileDataSize > AEAD_BUFF_SZ) {
            printf("This cipher algorithm only support input size less than 1M, exceed the size that EIP-130 can handle. (%d bytes)\n", iInputFileDataSize);
            printf("The encrypt/decrypt data may not be correct.\n");
            goto end;
        }

        if(iInputFileDataSize > 0) {
            //iInputFileDataSize = (iInputFileDataSize + (64-1)) & (~(64-1)); // Adding buffer for padding.

            if((bufIn = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Input buffer allocate error.\n");
            }
            if((bufOut = calloc(1, iInputFileDataSize)) == NULL) {
                printf("Output buffer allocate error.\n");
            }
        } else {
            bufIn = bufOut = NULL;
        }

        if((bufIn != NULL) && (bufOut != NULL)) {
            if ((ReadNo = fread(bufIn, 1, iInputFileDataSize, fpIn)) > 0) {
                if(iEncrypt == 0) {
                    int iReadCpTagNum = 0;
                    iReadCpTagNum = fread(bufCpTag, 1, TAG_SZ, fpCpTag);
                    if (iReadCpTagNum == 0) {
                        printf("Read Chacha20-Poly1305 tag fail!\n");
                    }
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, TAG_SZ, (void *)bufCpTag);
                }

                // Assign AAD data.
                if ((fpAad = fopen(aadPath,"rb")) != NULL) {
                    int iAadFileDataSize = 0;
                    unsigned char* pAadData;
                    int ret = -1;
                    fseek(fpAad, 0L, SEEK_END);
                    if ((iAadFileDataSize = ftell(fpAad)) == -1) {
                        printf("Read AAD file size error.\n ");
                        fclose(fpAad);
                        fpAad = NULL;
                    } else {
                        rewind(fpAad);

                        pAadData = OPENSSL_malloc(sizeof(char) * (iAadFileDataSize+1));
                        if(pAadData == NULL) {
                            printf("Allocate pAadData failed.\n");
                            goto end;
                        }
                        memset(pAadData, 0, (iAadFileDataSize+1));
                        ret = fread(pAadData, sizeof(char), (iAadFileDataSize+1), fpAad);
                        if (ret == 0) {
                            printf("Read AAD file fail\n");
                        }
                        EVP_CipherUpdate(ctx, NULL, &CryptNo, pAadData, iAadFileDataSize);
                        fprintf(stderr, "Indicated AAD data and using it.\n");
                        fclose(fpAad);
                        fpAad = NULL;
                        OPENSSL_free(pAadData);
                        pAadData = NULL;
                    }
                } else {
                    fprintf(stderr, "No AAD content indicated, ignore AAD.\n");
                }

                int rv = EVP_CipherUpdate(ctx, bufOut, &CryptNo, bufIn, ReadNo);

                if(iEncrypt == 1) {
                    if (rv <= 0) {
                        printf("Error: Cipher text NOT available.\n");
                        result = 0;
                    }
                } else {
                    if (rv <= 0) {
                        printf("Error: Plain text NOT available: tag verify failed.\n");
                        result = 0;
                    }
                }

                fwrite(bufOut, 1, CryptNo, fpOut);
                EVP_CipherFinal_ex(ctx, bufOut, &CryptNo);
                fwrite(bufOut, 1, CryptNo, fpOut);
                if(iEncrypt == 1) {
                    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, TAG_SZ, bufCpTag);
                    fwrite(bufCpTag, 1, TAG_SZ, fpCpTag);
                }
            }
            if(result == 1) {
                printf("Chacha20-Poly1305 cipher text generated successfully.\n");
            }
        }
    } else {
        if(strcmp(mode, "xts")) {
            if((bufIn = calloc(1, buff_sz)) == NULL) {
                printf("Input buffer allocate error.\n");
                goto end;
            }
            if((bufOut = calloc(1, buff_sz)) == NULL) {
                printf("Output buffer allocate error.\n");
                goto end;
            }

            if((bufIn != NULL) && (bufOut != NULL)) {
                while((ReadNo = fread(bufIn, 1, buff_sz, fpIn)) > 0) {
                    //CryptNo = sizeof(bufOut);
                    EVP_CipherUpdate(ctx, bufOut, &CryptNo, bufIn, ReadNo);
                    fwrite(bufOut, 1, CryptNo, fpOut);
                }
                EVP_CipherFinal_ex(ctx, bufOut, &CryptNo);
                fwrite(bufOut, 1, CryptNo, fpOut);
            }
            fpIn = NULL;
            // bufIn & bufOut will be released after the end tag. 
        } else {
            if(iInputFileDataSize > AEAD_BUFF_SZ) {
                printf("XTS mode only support input size less than 1M, exceed the size that EIP-130 can handle. (%d bytes)\n", iInputFileDataSize);
                printf("The encrypt/decrypt data may not be correct.\n");
                goto end;
            }

            if(iInputFileDataSize > 0) {
                iInputFileDataSize = (iInputFileDataSize + (64-1)) & (~(64-1)); // Adding buffer for padding.

                if((bufIn = calloc(1, iInputFileDataSize)) == NULL) {
                    printf("Input buffer allocate error.\n");
                }
                if((bufOut = calloc(1, iInputFileDataSize)) == NULL) {
                    printf("Output buffer allocate error.\n");
                }
            } else {
                bufIn = bufOut = NULL;
            }

            if((bufIn != NULL) && (bufOut != NULL)) {
                ReadNo = fread(bufIn, 1, iInputFileDataSize, fpIn);
                EVP_CipherUpdate(ctx, bufOut, &CryptNo, bufIn, ReadNo);
                fwrite(bufOut, 1, CryptNo, fpOut);
                EVP_CipherFinal_ex(ctx, bufOut, &CryptNo);
                fwrite(bufOut, 1, CryptNo, fpOut);
            }
        }
    }

end:
    if(bufIn) {
        free(bufIn);
        bufIn = NULL;
    }

    if(bufOut) {
        free(bufOut);
        bufOut = NULL;
    }

    EVP_CIPHER_CTX_free(ctx);

    if (szEnginePath != NULL) {
        ENGINE_cleanup();
        free(szEnginePath);
    }

    if(fpIn != NULL) {
        fclose(fpIn);
        fpIn = NULL;
    }

    if(fpOut != NULL) {
        fclose(fpOut);
        fpOut = NULL;
    }

    if(fpCpTag != NULL) {
        fclose(fpCpTag);
        fpCpTag = NULL;
    }

    if(inPath != NULL) {
        free(inPath);
        inPath = NULL;
    }

    if(outPath != NULL) {
        free(outPath);
        outPath = NULL;
    }

    if(keyPath != NULL) {
        free(keyPath);
        keyPath = NULL;
    }

    if(ivPath != NULL) {
        free(ivPath);
        ivPath = NULL;
    }

    if(algo != NULL) {
        free(algo);
        algo = NULL;
    }

    if(mode != NULL) {
        free(mode);
        mode = NULL;
    }

    return 0;
}

const EVP_CIPHER *get_evp_cipher(const char *szCipher, const char *szMode)
{
	const EVP_CIPHER *cipher;

	cipher	= NULL;

	if (strcasecmp(szCipher, "des") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_des_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_des_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_des_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_des_ofb();
		} else {
			printf("ERROR: Not support %s mode for cipher des.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "des-ede2") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_des_ede_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_des_ede_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_des_ede_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_des_ede_ofb();
		} else {
			printf("ERROR: Not support %s mode for cipher des-ede2.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "des-ede3") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_des_ede3_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_des_ede3_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_des_ede3_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_des_ede3_ofb();
		} else {
			printf("ERROR: Not support %s mode for cipher des-ede3.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aes-128") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aes_128_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aes_128_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aes_128_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aes_128_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aes_128_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aes_128_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aes_128_gcm();
		} else if (strcasecmp(szMode, "xts") == 0) {
			cipher = EVP_aes_128_xts();
		} else if (strcasecmp(szMode, "wrap") == 0) {
			cipher = EVP_aes_128_wrap();
		} else {
			printf("ERROR: Not support %s mode for cipher aes-128.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aes-192") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aes_192_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aes_192_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aes_192_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aes_192_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aes_192_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aes_192_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aes_192_gcm();
		} else if (strcasecmp(szMode, "wrap") == 0) {
			cipher = EVP_aes_192_wrap();
		} else {
			printf("ERROR: Not support %s mode for cipher aes-192.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aes-256") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aes_256_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aes_256_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aes_256_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aes_256_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aes_256_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aes_256_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aes_256_gcm();
		} else if (strcasecmp(szMode, "xts") == 0) {
			cipher = EVP_aes_256_xts();
		} else if (strcasecmp(szMode, "wrap") == 0) {
			cipher = EVP_aes_256_wrap();
		} else {
			printf("ERROR: Not support %s mode for cipher aes-256.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aria-128") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aria_128_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aria_128_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aria_128_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aria_128_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aria_128_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aria_128_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aria_128_gcm();
		} else {
			printf("ERROR: Not support %s mode for cipher aria-128.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aria-192") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aria_192_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aria_192_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aria_192_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aria_192_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aria_192_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aria_192_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aria_192_gcm();
		} else {
			printf("ERROR: Not support %s mode for cipher aria-192.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "aria-256") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_aria_256_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_aria_256_cbc();
		} else if (strcasecmp(szMode, "cfb") == 0) {
			cipher = EVP_aria_256_cfb();
		} else if (strcasecmp(szMode, "ofb") == 0) {
			cipher = EVP_aria_256_ofb();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_aria_256_ctr();
		} else if (strcasecmp(szMode, "ccm") == 0) {
			cipher = EVP_aria_256_ccm();
		} else if (strcasecmp(szMode, "gcm") == 0) {
			cipher = EVP_aria_256_gcm();
		} else {
			printf("ERROR: Not support %s mode for cipher aria-256.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "sm4") == 0) {
		if (strcasecmp(szMode, "ecb") == 0) {
			cipher = EVP_sm4_ecb();
		} else if (strcasecmp(szMode, "cbc") == 0) {
			cipher = EVP_sm4_cbc();
		} else if (strcasecmp(szMode, "ctr") == 0) {
			cipher = EVP_sm4_ctr();
		} else {
			printf("ERROR: Not support %s mode for cipher sm4.\n", szMode);
		}
	} else if (strcasecmp(szCipher, "chacha") == 0) {
		if (strcasecmp(szMode, "poly1305") == 0) {
			cipher = EVP_chacha20_poly1305();
		} else if (strcasecmp(szMode, "chacha20") == 0) {
			cipher = EVP_chacha20();
		} else {
			printf("ERROR: Not support %s mode for cipher chacha.\n", szMode);
		}
	} else {
		printf("ERROR: unsupport cipher %s\n", szCipher);
	}

	return cipher;
}
