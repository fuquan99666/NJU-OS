#include <stdio.h>
#include <stdlib.h>

__attribute__((section(".interp"), used))
static const char interp[] =
    "/lib64/ld-linux-x86-64.so.2";

void hello(void) {
    puts("Hello from shared library!");
}

__attribute__((force_align_arg_pointer, noreturn))
void entry(void) {
    hello();
    exit(0);
}