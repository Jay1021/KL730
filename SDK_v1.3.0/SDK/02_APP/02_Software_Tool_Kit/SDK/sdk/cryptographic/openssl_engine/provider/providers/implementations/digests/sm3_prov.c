/*
 * Copyright 2019-2021 The OpenSSL Project Authors. All Rights Reserved.
 *
 * Licensed under the Apache License 2.0 (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://www.openssl.org/source/license.html
 */

#include <openssl/crypto.h>
#include "internal/sm3.h"
#include "prov/digestcommon.h"
#include "prov/implementations.h"

/* ossl_sm3_functions */
IMPLEMENT_hw_digest_functions(sm3, SHA_SM3_HW_CTX,
                           SM3_CBLOCK, SM3_DIGEST_LENGTH, 0,
                           sm3_Init_hw, sm3_update_hw, sm3_final_hw)
