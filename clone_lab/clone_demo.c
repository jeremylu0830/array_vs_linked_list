/*
 * clone_demo.c — 用同一支程式切換 clone() 的 flags,
 *                觀察 process(fork-like)與 thread(pthread-like)的差異。
 *
 *   ./clone_demo proc     以 SIGCHLD 建立(不共享,像 fork)
 *   ./clone_demo thread   以 CLONE_VM|FS|FILES|SIGHAND|THREAD(像 pthread)
 *
 * 觀察重點:
 *   1. getpid()(TGID) 與 gettid()(TID) 是否相同
 *   2. global 變數改一邊,另一邊是否跟著變(位址空間是否共享)
 */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/syscall.h>
#include <sys/types.h>

#define STACK_SIZE (1024 * 1024)

/* 用來觀察「記憶體是否共享」的 global 變數 */
int global_var = 100;

static pid_t gettid_(void) { return (pid_t)syscall(SYS_gettid); }

static int child_fn(void *arg)
{
    printf("  [child ] getpid(TGID)=%d  gettid(TID)=%d  "
           "global_var=%d  (&global_var=%p)\n",
           getpid(), gettid_(), global_var, (void *)&global_var);

    global_var = 999;                 /* 修改共享/私有記憶體 */
    printf("  [child ] 已將 global_var 改成 999\n");

    /* clone() 的 child 從 fn return 會呼叫 _exit(),不會 flush stdio,
     * 這裡手動 flush,proc 模式下才看得到 child 的輸出。 */
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv)
{
    const char *mode = (argc > 1) ? argv[1] : "proc";

    /* thread-like:共享 VM / FS / FILES / SIGHAND,且同一 thread group */
    int thread_flags = CLONE_VM | CLONE_FS | CLONE_FILES |
                       CLONE_SIGHAND | CLONE_THREAD;

    int flags;
    if (strcmp(mode, "thread") == 0)
        flags = thread_flags;         /* 像 pthread */
    else
        flags = SIGCHLD;              /* 像 fork:不共享,結束時送 SIGCHLD */

    char *stack = malloc(STACK_SIZE);
    if (!stack) { perror("malloc"); exit(1); }
    char *stack_top = stack + STACK_SIZE;   /* x86 stack 由高往低長 */

    printf("[parent] mode=%-6s getpid(TGID)=%d gettid(TID)=%d "
           "global_var=%d (&global_var=%p) flags=0x%x\n",
           mode, getpid(), gettid_(), global_var,
           (void *)&global_var, flags);

    pid_t pid = clone(child_fn, stack_top, flags, NULL);
    if (pid == -1) { perror("clone"); free(stack); exit(1); }
    printf("[parent] clone() 回傳新 task 的 kernel TID = %d\n", pid);

    if (strcmp(mode, "thread") == 0) {
        /* CLONE_THREAD 的 task 不能用 waitpid();
         * 記憶體共享,直接自旋等 child 改值即可。 */
        while (global_var != 999)
            usleep(1000);
    } else {
        int status;
        waitpid(pid, &status, 0);
    }

    printf("[parent] child 結束後,parent 看到的 global_var = %d\n",
           global_var);
    printf("[parent] --> %s\n\n",
           global_var == 999 ? "記憶體有共享 (thread 特徵)"
                             : "記憶體未共享,各自一份 (process 特徵)");

    free(stack);
    return 0;
}
