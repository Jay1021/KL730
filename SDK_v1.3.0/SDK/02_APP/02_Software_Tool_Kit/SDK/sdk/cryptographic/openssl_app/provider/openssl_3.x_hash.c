/*
 *******************************************************************************
 *  Copyright (c) 2010-2022 VATICS(KNERON) Inc. All rights reserved.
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
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/provider.h>
#include <unistd.h>

#define BUFFER_SIZE     16*1024
#define ITERATION_TIMES 1
#define DEFAULT_OUTPUT_FILE_NAME_SHA	        "hash_sha_output.txt"


void help(char* app)
{
    printf("Usage: %s -i input_file -m mode -e engine.so_path\n", app);
    printf("ex: ./openssl_cipher -i in.txt -m sha1 -e libSecretSkin.so.1.0.0.0\n\n");
    printf("Support mode: sha1, sha224, sha256, sha384, sha512\n");
}

int main(int argc, char **argv)
{
    const EVP_MD    *md;
    EVP_MD_CTX		*ctx = NULL;
    FILE            *fpIn = NULL, *fpOut = NULL;
    char            *inPath = NULL, *szOutputPath = NULL, *mode = NULL, *szProviderPath = NULL, *szProviderName = NULL;
    unsigned char   digest[EVP_MAX_MD_SIZE];
    unsigned char   *buffer = NULL;
    const char*       md_name;
    int             ReadNo, i, ch;
    unsigned int    olen;
    int 			ret = -1;
    OSSL_LIB_CTX *libctx = NULL;
    OSSL_PROVIDER *prov = NULL;

    while ((ch = getopt(argc, argv, "i:o:m:e:n:")) != -1) {
        switch(ch) {
            case 'i':
                inPath = strdup(optarg);
                break;
            case 'o':
                szOutputPath = strdup(optarg);
                break;
            case 'm':
                mode = strdup(optarg);
                break;
            case 'e':
                szProviderPath = strdup(optarg);
                break;
            case 'n':
                szProviderName = strdup(optarg);
                break;
            default:
                help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (inPath == NULL || mode == NULL) {
        help(argv[0]);
        exit(EXIT_FAILURE);
    }

    //==== Adding the following to use the Provider ====

    if (szProviderPath != NULL) {
       printf("load provider !!!!, path = %s\n", szProviderPath);
	OSSL_PROVIDER_set_default_search_path(libctx, szProviderPath);
	prov = OSSL_PROVIDER_load(libctx, szProviderName);
	if(prov == NULL)
		printf("OSSL_PROVIDER_load fail\n");
        //=======================================================
    }
    //=======================================================

    ctx = EVP_MD_CTX_new();
    if(ctx == NULL){
        printf("EVP_CIPHER_CTX_new\n");
        goto end;
    }

    EVP_add_digest(EVP_sha1());
#ifdef _DCE_SHA256_
    EVP_add_digest(EVP_sha256());
    EVP_add_digest(EVP_sha224());
#endif // _DCE_SHA256_
#ifdef _DCE_SHA512_
    EVP_add_digest(EVP_sha512());
    EVP_add_digest(EVP_sha384());
#endif // _DCE_SHA512_
    if ( (buffer = calloc(1, BUFFER_SIZE)) == NULL ) {
        fprintf(stderr, "Out of memory!\n");
        goto end;
    }

    if ( !(md = EVP_get_digestbyname(mode)) ) {
        fprintf(stderr, "Fail to get digest by name, mode=%s.\n", mode);
        goto end;
    }

    md_name = EVP_MD_name(md);

    for (i=0; i<ITERATION_TIMES; i++)
    {
        unsigned int j;

        if ((fpIn=fopen(inPath, "r")) == NULL)
        {
            fprintf(stderr, "Open file %s failed.\n", argv[1]);
            goto end;
        }
        EVP_DigestInit_ex(ctx, md, NULL);
        ReadNo=fread(buffer, 1, BUFFER_SIZE, fpIn);
        while (ReadNo == BUFFER_SIZE)
        {
            EVP_DigestUpdate(ctx, buffer, BUFFER_SIZE);
            ReadNo=fread(buffer, 1, BUFFER_SIZE, fpIn);
        }
        EVP_DigestUpdate(ctx, buffer, ReadNo);
        EVP_DigestFinal_ex(ctx, digest, &olen);

        fclose(fpIn);

        printf("%s(%s) = ", md_name, inPath);
        for (j=0; j<olen; j++)
        {
            printf("%02x", digest[j]);
        }
        printf("\n");

        if(szOutputPath == NULL) {
            fpOut = fopen (DEFAULT_OUTPUT_FILE_NAME_SHA,"wb");
        } else {
            fpOut = fopen (szOutputPath,"wb");
        }

        fwrite(digest, sizeof(char), olen, fpOut);
        printf("Hash result has been save to %s.\n", (szOutputPath!=NULL)?szOutputPath:DEFAULT_OUTPUT_FILE_NAME_SHA);
        fclose(fpOut);
    }

end:
    if(szProviderPath != NULL) {
        EVP_MD_CTX_free(ctx);
        free(szProviderPath);
    }

    if (buffer) 
        free(buffer);
    
    return ret;
}
