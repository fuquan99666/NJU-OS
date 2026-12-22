#define STACK_SIZE 64 * 1024 // 协程的堆栈大小初始化为 64KB
#define CO_SIZE 128     // 最大协程数量

struct co* co_start(const char *name, void (*func)(void *), void *arg);
void co_yield();
void co_wait(struct co *co);
