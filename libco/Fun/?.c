#include <stdio.h>
#include <ucontext.h>

int main(void) {
    ucontext_t ctx;

    getcontext(&ctx);
    puts("Hello");
    setcontext(&ctx);
}