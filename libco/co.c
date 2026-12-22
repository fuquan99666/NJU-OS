#include "co.h"
#include <stdlib.h>
#include <stdint.h>
#include <setjmp.h>
#include <stdio.h>


enum co_status {
    CO_NEW = 1, // 新创建，还未执行过
    CO_RUNNING, // 已经执行过
    CO_WAITING, // 在 co_wait 上等待
    CO_DEAD,    // 已经结束，但还未释放资源
};


struct co {
    const char *name;
    void (*func)(void *); // co_start 指定的入口地址和参数
    void *arg;

    enum co_status status;  // 协程的状态
    struct co *    waiter;  // 是否有其他协程在等待当前协程
    jmp_buf        context; // 寄存器现场, 需要注意的是 setjmp 不会保存整个栈！
    uint8_t        stack[STACK_SIZE]; // 协程的堆栈
};

// 当前正在运行的协程
static struct co *current = NULL;

// 全部 co 
static int co_count = 0;
static struct co* co_array[CO_SIZE];

static inline void
stack_switch_call(void *sp, void *entry, uintptr_t arg) {
    asm volatile (
#if __x86_64__
        "movq %0, %%rsp; movq %2, %%rdi; jmp *%1"
          :
          : "b"((uintptr_t)sp),
            "d"(entry),
            "a"(arg)
          : "memory"
#else
        "movl %0, %%esp; movl %2, 4(%0); jmp *%1"
          :
          : "b"((uintptr_t)sp - 8),
            "d"(entry),
            "a"(arg)
          : "memory"
#endif
    );
}

static struct co main_co;

__attribute__((constructor))
static void co_init(void) {
    main_co.name = "main";
    main_co.status = CO_RUNNING;
    main_co.waiter = NULL;

    current = &main_co;
    co_array[co_count++] = &main_co;
}

void coroutine_wrapper(struct co *co) {
    co->func(co->arg);

    // if the coroutine function returns, mark it as dead and recover its waiter if any
    current->status = CO_DEAD;
    if (current->waiter) {
        current->waiter->status = CO_RUNNING;
    }

    // maybe we can free the coroutine here, but just left it to co_wait to free it 

    co_yield(); // yield to other coroutines

    __builtin_unreachable();
}

// Caller 创建一个新协程
struct co *co_start(const char *name, void (*func)(void *), void *arg) {

    // 1. 分配协程结构体
    struct co *co = malloc(sizeof(struct co));
    if (!co) {
        fprintf(stderr, "Failed to allocate memory for coroutine\n");
        return NULL;
    }

    co->name = name;
    co->func = func;
    co->arg = arg;
    co->status = CO_NEW;
    co->waiter = NULL; // 暂时没有人 wait 新协程

    // 对于一个新建协程，尚且没有它的上下文，所以先跳过

    // 2. 将协程加入全局数组
    if (co_count >= CO_SIZE) {
        fprintf(stderr, "Maximum number of coroutines reached\n");
        free(co);
        return NULL;
    }
    co_array[co_count++] = co;

    return co;
}

void co_wait(struct co *co) {
    if (co->status != CO_DEAD) {
        // 还没有结束，wait
        co->waiter = current;
        current->status = CO_WAITING; 
        co_yield(); // 切换到其他协程执行
    }

    // wait 被唤醒 or co 已经结束
    // 将 co 从全局数组中移除
    for (int i = 0; i < co_count; ++i) {
        if (co_array[i] == co) {
            // 将最后一个协程移动到当前位置
            co_array[i] = co_array[co_count - 1];
            co_count--;
            break;
        }
    }
    free(co); // 等待的协程结束后，释放资源
}

void co_yield() {
    if (setjmp(current->context) == 0) {
        // 保存上下文并切换到其他协程
        // 随机挑选一个协程
        while(1) {
            int idx = rand() % co_count;
            struct co *next = co_array[idx];

            if (next->status == CO_RUNNING) {
                current = next;
                longjmp(next->context, 1);
            } else if (next->status == CO_NEW) {
                // For a new coroutine, we didn't have its context yet, so we just need to call its function directly
                current = next;
                next->status = CO_RUNNING;
                stack_switch_call(next->stack + STACK_SIZE,(void *)coroutine_wrapper, (uintptr_t)next);
            }

        }

    } else {
        // printf("Coroutine %s resumed\n", current->name);
    }
    return;
}
