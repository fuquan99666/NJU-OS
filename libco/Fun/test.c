#include <stdio.h>
#include <dlfcn.h>

int main(void) {
    void *handle = dlopen("./fun.so", RTLD_NOW);

    if (!handle) {
        puts(dlerror());
        return 1;
    }

    void (*hello)(void) = dlsym(handle, "hello");

    if (!hello) {
        dlclose(handle);
        return 2;
    }

    hello();

    dlclose(handle);
    return 0;
}