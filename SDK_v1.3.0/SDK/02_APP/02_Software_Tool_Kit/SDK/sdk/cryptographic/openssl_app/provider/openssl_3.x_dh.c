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

#define DEFAULT_PRIVKEY_FILE_NAME              "dh_private_key.txt"
#define DEFAULT_PUBKEY_FILE_NAME               "dh_public_key.txt"
#define DEFAULT_SHARED_SECRET_FILE_NAME   "dh_sharedsecret.txt"

#define DEFAULT_DH_PUBKEY_FILE_NAME	"DH_public_key.txt"
#define DEFAULT_DH_PRIVKEY_FILE_NAME "DH_private_key.txt"

#define MODE_DH_KEYGEN_1                                1
#define MODE_DH_GENERATE_SHARE_SECRET_2                 2

#define PARAM_1024_160_0          0
#define PARAM_2048_224_1          1
#define PARAM_2048_256_2          2

static void help(char* app)
{
    printf("Usage: %s \n", app);
    printf("-m \n");
    printf("      1: Using indicated param to generate key pair. \n");
    printf("      2: Using indicated param and indicated key pair to generate shared secret. \n");
    printf("-p param (0:DH_get_1024_160, 1:DH_get_2048_224, 2: DH_get_2048_256\n");
    printf("-k private key PEM file  -K public key PEM file \n");
    printf("-x shared secret file(only for mode 2)\n");
    printf("-e engine.so_path \n");
    printf("-n provider_name \n");
    printf("-h help \n");
}

int main(int argc, char** argv) 
{
    EVP_PKEY *pkey = NULL, *pkey2 = NULL;
    unsigned char *pSecret = NULL;
    size_t secret_len = 0;
    EVP_PKEY_CTX *pctx = NULL;
    OSSL_LIB_CTX *libctx = NULL;
    OSSL_PROVIDER *prov = NULL;
    char *szProviderPath = NULL, *szProviderName = NULL, *szPrivateKeyPath = NULL, *szPublicKeyPath = NULL, *szSharedSecretPath = NULL;
    FILE *fpPrivKey = NULL, *fpPubKey = NULL, *fpShareSecret = NULL;
    OSSL_PARAM params[3];
    int mode = 0, param = 0;
    int ch = -1;

    while ((ch = getopt(argc, argv, "m:p:k:K:x:e:n:h:")) != -1) {
        switch(ch) {
            case 'm':
                mode = atoi(optarg);
                break;
            case 'p':
                param = atoi(optarg);
                break;
            case 'k':
                szPrivateKeyPath = strdup(optarg);
                break;
            case 'K':
                szPublicKeyPath = strdup(optarg);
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

    if (!OPENSSL_init_crypto(OPENSSL_INIT_LOAD_CONFIG, NULL)) 
    	printf("OPENSSL_init_crypto fail!!!!\n");

    if (szProviderPath != NULL) {
       printf("load provider !!!!, path = %s\n", szProviderPath);
	OSSL_PROVIDER_set_default_search_path(libctx, szProviderPath);
	prov = OSSL_PROVIDER_load(libctx, szProviderName);
	if(prov == NULL)
		printf("OSSL_PROVIDER_load fail\n");
        //=======================================================
    }

    pctx = EVP_PKEY_CTX_new_from_name(NULL, "DH", NULL);
    if(!pctx){
        printf("EVP_PKEY_CTX_new_from_name error.\n");
        goto err;
    }

    if(mode == MODE_DH_KEYGEN_1) {
        if(param == PARAM_1024_160_0) {
            params[0] = OSSL_PARAM_construct_utf8_string("group", "dh_1024_160", 0);
        } else if (param == PARAM_2048_224_1){
            params[0] = OSSL_PARAM_construct_utf8_string("group", "dh_2048_224", 0);
        } else if (param == PARAM_2048_256_2){
            params[0] = OSSL_PARAM_construct_utf8_string("group", "dh_2048_256", 0);
        }

        params[1] = OSSL_PARAM_construct_end();

        if (EVP_PKEY_keygen_init(pctx) <= 0) {
            printf("EVP_PKEY_keygen_init error.\n");
            goto err;
        }

        if (EVP_PKEY_CTX_set_params(pctx, params) <= 0) {
          printf("EVP_PKEY_CTX_set_params error.\n");
        }

        if (EVP_PKEY_keygen(pctx, &pkey) <= 0) {
            printf("EVP_PKEY_generate error.\n");
        }

        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"wb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"wb");
        }

        if (PEM_write_PrivateKey(fpPrivKey, pkey, NULL, NULL, 0, NULL, NULL) < 1) {
            printf("PEM_write_PrivateKey failed.\n");
            goto err;
        }

        printf("DH private key has been save to %s.\n", (szPrivateKeyPath!=NULL)?szPrivateKeyPath:DEFAULT_PRIVKEY_FILE_NAME);

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"wb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"wb");
        }

        if (PEM_write_PUBKEY(fpPubKey, pkey) < 1) {
            printf("PEM_write_PUBKEY failed.\n");
            goto err;
        }

        printf("DH public key has been save to %s.\n", (szPublicKeyPath!=NULL)?szPublicKeyPath:DEFAULT_PUBKEY_FILE_NAME);
    } else if (mode == MODE_DH_GENERATE_SHARE_SECRET_2) {
        if(szPrivateKeyPath == NULL) {
            fpPrivKey = fopen (DEFAULT_PRIVKEY_FILE_NAME,"rb");
        } else {
            fpPrivKey = fopen (szPrivateKeyPath,"rb");
        }

        if(fpPrivKey == NULL) {
            printf("Private key file is NOT available.\n ");
            goto err;
        }

        if ((pkey = PEM_read_PrivateKey(fpPrivKey, NULL, NULL, NULL)) == NULL) {
            printf("Error reading private key.\n");
            goto err;
        }

        if(szPublicKeyPath == NULL) {
            fpPubKey = fopen (DEFAULT_PUBKEY_FILE_NAME,"rb");
        } else {
            fpPubKey = fopen (szPublicKeyPath,"rb");
        }

        if(fpPubKey == NULL) {
            printf("PubKey file is NOT available.\n ");
            goto err;
        }

        if ((pkey2 = PEM_read_PUBKEY(fpPubKey, NULL, NULL, NULL)) == NULL) {
            printf("PEM_read_PUBKEY failed.\n");
            goto err;
        }

        if((pctx = EVP_PKEY_CTX_new(pkey, NULL)) == NULL) {
            printf("EVP_PKEY_CTX_new error.\n");
            goto err;
        }

        // Gen shared secret
        if (EVP_PKEY_derive_init(pctx) != 1) {
            printf("EVP_PKEY_derive_init error.\n");
            goto err;
        }

        if (EVP_PKEY_derive_set_peer(pctx, pkey2) <= 0) {
            printf("EVP_PKEY_derive_set_peer error. \n");
            goto err;
        }

        if (EVP_PKEY_derive(pctx, NULL, &secret_len) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

        if(secret_len > 0) {
            pSecret = (unsigned char*)calloc(1, secret_len);
        }

        if(pSecret == NULL) {
            printf("Allocate pSecret failed.\n");
            goto err;
        }

        if (EVP_PKEY_derive(pctx, pSecret, &secret_len) != 1) {
            printf("EVP_PKEY_derive error.\n");
            goto err;
        }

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
    EVP_PKEY_CTX_free(pctx);

    if(pkey) {
        EVP_PKEY_free(pkey);
        pkey = NULL;
    }

    if(pkey2) {
        EVP_PKEY_free(pkey2);
        pkey2 = NULL;
    }

    if(fpPubKey) {
        fclose(fpPubKey);
    }

    if(fpPrivKey) {
        fclose(fpPrivKey);
    }

    if(pSecret) {
        free(pSecret);
        pSecret = NULL;
    }

    if(prov)
        OSSL_PROVIDER_unload(prov);

    return 0;
}
