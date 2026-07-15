/*
 * clone_toggle.c — 逐一觀察「單一 flag」對行為的影響。
 *
 * 用法: ./clone_toggle 0xHEX
 *   例: ./clone_toggle 0x0        純 fork 語意(不共享)
 *       ./clone_toggle 0x100      只加 CLONE_VM(共享記憶體,但不同 thread group)
 *       ./clone_toggle 0x400      只加 CLONE_FILES(共享 fd 表)
 *       ./clone_toggle 0x10f00    VM|FS|FILES|SIGHAND|THREAD(完整 thread)
 *
 * 程式會回報:記憶體是否共享、fd 是否共享、TGID/TID。
 * 注意:CLONE_THREAD 需搭配 SIGHAND+VM,否則 clone() 會回傳 EINVAL。
 */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/syscall.h>

#define STACK_SIZE (1024 * 1024)

int   shared_mem = 100;
int   opened_fd  = -1;   /* child 打開的 fd,parent 用來測 CLONE_FILES */

static pid_t gettid_(void) { return (pid_t)syscall(SYS_gettid); }

static int child_fn(void *arg)
{
    shared_mem = 999;
    opened_fd = open("/dev/null", O_RDONLY);   /* 開一個 fd */
    printf("  [child ] TGID=%d TID=%d  改 shared_mem=999, 開 fd=%d\n",
           getpid(), gettid_(), opened_fd);
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv)
{
    int extra = (argc > 1) ? (int)strtol(argv[1], NULL, 0) : 0;

    /* 若含 CLONE_THREAD 就不能送 exit_signal;否則加 SIGCHLD 方便 waitpid */
    int flags = extra;
    int is_thread = (extra & CLONE_THREAD);
    if (!is_thread) flags |= SIGCHLD;

    char *stack = malloc(STACK_SIZE);
    char *stack_top = stack + STACK_SIZE;

    printf("[parent] flags=0x%x TGID=%d TID=%d\n",
           flags, getpid(), gettid_());

    pid_t pid = clone(child_fn, stack_top, flags, NULL);
    if (pid == -1) { perror("clone (旗標組合可能不合法)"); free(stack); exit(1); }

    if (is_thread) {
        while (shared_mem != 999) usleep(1000);
        usleep(10000);
    } else {
        int st; waitpid(pid, &st, 0);
    }

    /* 判斷 CLONE_FILES:child 開的 fd 在 parent 這邊是否也有效 */
    int fd_shared = 0;
    if (opened_fd >= 0) {
        fd_shared = (fcntl(opened_fd, F_GETFD) != -1);
    }

    printf("[parent] 記憶體共享(CLONE_VM)   : %s\n",
           shared_mem == 999 ? "YES" : "no");
    printf("[parent] fd 表共享(CLONE_FILES) : %s\n",
           fd_shared ? "YES" : "no");
    printf("[parent] 同一 thread group       : %s (getpid 相同 = 是 thread)\n\n",
           (extra & CLONE_THREAD) ? "YES" : "no");

    free(stack);
    return 0;
}
