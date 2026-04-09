#ifndef MEM_UTILS_H
#define MEM_UTILS_H

#include <stdlib.h>
#include <stdio.h>

#define CHECK_ALLOC(p)\
    do {\
        if((p) == NULL) {\
            fprintf(stderr, "Memory Allocate failed at %s: %d\n", __FILE__, __LINE__);\
            exit(EXIT_FAILURE);\
        }\
    } while (0)
    

#endif