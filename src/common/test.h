#pragma once
#include <cstdio>

inline int counter = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "%s:%i: CHECK failed: %s\n", \
            __FILE__, __LINE__, #condition); \
            ++counter; \
        } \
    } while(0)

inline bool exit_code_() {
    return counter != 0;
}
