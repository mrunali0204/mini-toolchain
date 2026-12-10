#include "test1.h"
#define DEBUG 1

/* this comment disappears */
int main() {
    int x = SIZE; // so does this
#ifdef DEBUG
    x = x + 1;
#else
    x = x - 1;
#endif
#ifndef MISSING
    x = x * 2;
#endif
    return x;
}
