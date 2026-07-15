# clone() 如何區隔 process 與 thread — 實驗

## 核心觀念

Linux 核心裡 process 與 thread **沒有本質差異**,兩者都是一個 `task_struct`
(排程單位)。「thread」只是和別的 task **共享了大部分資源**的 task。
決定共享與否的是 `clone()` 的 flags:

| Flag | 值 | 設了代表共享 |
|------|-----|------|
| `CLONE_VM`      | 0x100   | 位址空間(同一份記憶體) |
| `CLONE_FS`      | 0x200   | cwd / root / umask |
| `CLONE_FILES`   | 0x400   | 檔案描述子表 |
| `CLONE_SIGHAND` | 0x800   | signal handler |
| `CLONE_THREAD`  | 0x10000 | 同一 thread group → `getpid()` 相同 |

**判別關鍵是 `CLONE_THREAD`**:設了它,新 task 與原 task 同一 thread group,
`getpid()`(TGID)相同、僅 `gettid()`(TID)不同 → 這才是 thread。
沒設則有自己的 TGID → 是獨立的 process。

依賴鏈:`CLONE_THREAD` 需要 `CLONE_SIGHAND`,`CLONE_SIGHAND` 需要 `CLONE_VM`,
所以真正的 thread 必定共享記憶體。

- `fork()`  ≈ `clone(SIGCHLD)`(幾乎不共享,COW 複製記憶體)
- `pthread_create()` ≈ `clone(CLONE_VM|FS|FILES|SIGHAND|THREAD|...)`

## 檔案

| 檔案 | 說明 |
|------|------|
| `clone_demo.c`    | 切換 proc / thread 兩模式,比對 TGID/TID 與記憶體共享 |
| `clone_toggle.c`  | 逐一 toggle 單一 flag,觀察記憶體 / fd / thread group |
| `pthread_demo.c`  | 給 strace 對照 pthread_create 與 fork 的 clone 旗標 |
| `run_experiment.sh` | 一鍵跑完全部實驗並收集 `/proc` 觀察數據 |

## 執行

```sh
make            # 編譯
make run        # 或 ./run_experiment.sh,跑完整實驗
```

單獨測試:

```sh
./clone_demo proc          # fork 語意
./clone_demo thread        # pthread 語意
./clone_toggle 0x100       # 只加 CLONE_VM
strace -f -e trace=clone,clone3,fork ./pthread_demo
```

## 分析方式(方法論)

1. **變因法**:固定程式邏輯,只改 flags,逐一開關觀察對應現象,建立
   「flag ↔ 行為」對照表(`clone_toggle`)。
2. **syscall 追蹤**:`strace -f -e trace=clone,clone3` 直接看核心收到的旗標。
3. **識別碼**:程式內比對 `getpid()`(TGID)與 `syscall(SYS_gettid)`(TID)。
4. **/proc 觀察**:`/proc/<pid>/status` 的 `Tgid/Pid/Threads`;
   `/proc/<pid>/task/` 每條 thread 一個目錄;`ps -eLf` 的 `LWP` 欄。
5. **記憶體共享驗證**:比對 `/proc/<pid>/maps`,或用共享 global 變數寫入測試。
6. **fd 共享驗證**:一邊 `open()` 後看另一邊 fd 是否有效(驗 `CLONE_FILES`)。
