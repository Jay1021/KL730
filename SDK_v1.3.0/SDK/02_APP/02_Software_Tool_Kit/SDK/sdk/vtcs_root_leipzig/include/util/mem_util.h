#ifndef MEM_UTIL_H
#define MEM_UTIL_H

/* The header file is meant for some macros providing utilities for manipulating pointer. */

#include <stdint.h>

/* It's LP64 data madel on 64 bit machine & ILP32 data model on 32 bit machine in Linux, */
/* so data type ((unsigned) long) is enough for a pointer. */
/* But it's undefined behavior to convert integer and pointer directly, so following macros are legal ways to do so, mentioned in C89. */

/* example: */

/* int i = 3; */
/* int *p = &i; */

/* long s = addr2sint(p); */
/* unsigned long u = addr2uint(p); */

/* printf("%p, %p\n", uint2addr(u), sint2addr(s)); */

#define addr2uint(P) ( (uintptr_t) (void *) (P) )
#define uint2addr(U) ( (void *) (uintptr_t) (U) )

#define addr2sint(P) ( ( intptr_t) (void *) (P) )
#define sint2addr(S) ( (void *) ( intptr_t) (S) )

/* It's legal to substract two pointer of the same data type directly, and the result would be the byte distance divide the size of the data type, with return type (ptrdiff_t). */
/* If pointers are of (char), we can get the byte distance between them with the following macro. */
/* The (ptrdiff_t) can be accepted by printf; in addition, (long) is enough for it. */

/* expample: */

/* int array[5] = { 0 }; */
/* int *x = &array[3]; */
/* int *y = &array[1]; */

/* printf("%td\n", addrdiff(x, y)); */
/* printf("%ld\n", (long) addrdiff(x, y)); */
/* // The result would be (1 - 3) * sizeof(int) = -8 */


#define addrdiff(X, Y) ( (char *) (void *) (X) - (char *) (void *) (Y) )

#endif
