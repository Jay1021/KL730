#include <string.h>
#include <stdio.h>

#include "SecretSkin_Rand.h"


/* Prepare structure for registration */
RAND_METHOD SecretSkin_rand_md = {
    NULL,                       /* seed */
    SecretSkin_rand_bytes,         /* bytes */
    NULL,                       /* cleanup */
    NULL,                       /* add */
    SecretSkin_rand_bytes,         /* pseudorand */
    SecretSkin_rand_status,        /* rand status */
};

int SecretSkin_rand_bytes(unsigned char *ptRandomNum, int dwSize)
{
    if (ptRandomNum == NULL)
        return 0;

    if (VMF_DCE_RandomNumGenerator(ptRandomNum, dwSize)) {
        return 0;
    }

    return 1;
}

int SecretSkin_rand_status(void)
{
    return 1;
}


