/*
 * pthread_demo.c — 給 strace 用,對照 pthread_create 與 fork
 *                  在底層各自傳給 clone 的旗標。
 *
 *   strace -f -e trace=clone,clone3,fork ./pthread_demo
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static void *worker(void *arg) { return NULL; }

int main(void)
{
    pthread_t t;
    pthread_create(&t, NULL, worker, NULL);  /* 底層 clone/clone3 + 共享旗標 */
    pthread_join(t, NULL);

    if (fork() == 0) _exit(0);                /* fork 也是 clone 的包裝 */
    return 0;
}
