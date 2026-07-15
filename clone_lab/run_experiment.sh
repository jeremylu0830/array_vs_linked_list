#!/usr/bin/env bash
# run_experiment.sh — 一鍵跑完所有 clone 實驗並收集觀察數據
set -u
cd "$(dirname "$0")"

line() { printf '=%.0s' {1..70}; echo; }

make -s all

line; echo "實驗一:process-like vs thread-like(記憶體/PID 對照)"; line
./clone_demo proc
./clone_demo thread

line; echo "實驗二:逐一 toggle 單一 flag"; line
echo "[0x0]     純 fork(不共享)"       ; ./clone_toggle 0x0
echo "[0x100]   只加 CLONE_VM"           ; ./clone_toggle 0x100
echo "[0x500]   CLONE_VM|CLONE_FILES"    ; ./clone_toggle 0x500
echo "[0x10f00] 完整 thread 旗標"        ; ./clone_toggle 0x10f00

line; echo "實驗三:strace 抓真實 clone 旗標(pthread_create vs fork)"; line
strace -f -e trace=clone,clone3,fork ./pthread_demo 2>&1 | grep -E "clone|fork" | head -10

line; echo "實驗四:/proc 觀察一個多執行緒行程"; line
# 背景跑一個會存活數秒、含 4 條 thread 的程式
cat > /tmp/_thr_$$.c <<'EOF'
#define _GNU_SOURCE
#include <pthread.h>
#include <unistd.h>
static void *w(void *a){ sleep(5); return 0; }
int main(){ pthread_t t[3];
  for(int i=0;i<3;i++) pthread_create(&t[i],0,w,0);
  sleep(5); return 0; }
EOF
gcc -O0 /tmp/_thr_$$.c -o /tmp/_thr_$$ -lpthread
/tmp/_thr_$$ &
BGPID=$!
sleep 1
echo "--- /proc/$BGPID/status (擷取 Tgid/Pid/Threads) ---"
grep -E "^(Name|Tgid|Pid|Threads):" /proc/$BGPID/status
echo "--- /proc/$BGPID/task/ 下每條 thread 一個目錄(TID) ---"
ls /proc/$BGPID/task/
echo "--- ps -L (LWP 欄即 TID) ---"
ps -L -p $BGPID -o pid,tid,lwp,comm
wait $BGPID
rm -f /tmp/_thr_$$ /tmp/_thr_$$.c

line; echo "完成。"; line
