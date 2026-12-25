# Windows x64 用户级线程库

库采用单线程多协程模型，所有库接口都须由同一个 Windows 线程调用。调度器通过 FIFO 就绪队列调度多个用户级线程。用户级线程各有一块私有栈，在主动让出、等待另一个线程或结束时把控制权交还给调度器。

## 构建和演示

项目使用 Windows x64 MinGW-w64 GCC、GNU assembler 和 GNU binutils。请在 MSYS2 UCRT64 终端中运行命令，并确保 `gcc`、`ar` 和 `make` 已经在 PATH 中。

```sh
make
make run
```

`make` 默认生成 Release 版本。也可以使用下面的目标：

```sh
make debug
make release
make CONFIG=Debug run
make clean
```

构建产物位于 `_build/Release` 或 `_build/Debug`。静态库是 `libuthread.a`，演示程序是 `uthread_demo.exe`。演示中 A、B、C 先按创建顺序运行。A 等待 B，B 撤销已经让出的 C 并退出，A 随后恢复。程序检查三者的最终状态，并打印 `PASS`。

## 状态和接口

| 操作 | 状态转换 |
| --- | --- |
| `uthread_create` | 创建线程并置为 `READY` |
| `uthread_run` | 将队首线程从 `READY` 切换为 `RUNNING` |
| `uthread_yield` | 将当前线程从 `RUNNING` 放回就绪队列尾部 |
| `uthread_join` | 目标尚未结束时，当前线程从 `RUNNING` 进入 `WAITING` |
| 入口函数返回 | 当前线程从 `RUNNING` 进入 `FINISHED` |
| `uthread_cancel` | 将 `READY` 或 `WAITING` 的线程置为 `CANCELLED` |
| 目标结束或被撤销 | 等待它的线程从 `WAITING` 进入 `READY` |

`uthread_join` 须由同一调度器中的用户级线程调用。等待目标被撤销时返回 `UTHREAD_JOIN_CANCELLED`，发现循环等待时返回 `UTHREAD_JOIN_CYCLE`。`uthread_cancel` 会丢弃目标线程剩余的调用栈，因此线程自行申请的资源需要由应用管理。调度器回收终止线程的栈，线程句柄保留至 `uthread_scheduler_destroy`，供查询状态或等待使用。

## 汇编切换

- `core/uthread.c` 实现就绪队列、状态管理、栈分配和回收。每个用户级线程用 `VirtualAlloc` 分配 256 KiB 可用栈，栈底留有一页不可访问的内存。
- `core/uthread_switch.S` 保存当前的栈指针、继续地址、非易失通用寄存器、`XMM6`–`XMM15` 和浮点控制状态。切换时更新 Windows 线程环境块记录的栈边界，恢复目标寄存器和栈指针，再用 `ret` 继续目标线程。
- 新线程的继续地址设置成汇编启动函数。初始栈留有返回地址槽和 Windows x64 所需的 32 字节参数暂存区。启动函数按 ABI 将线程指针传给 C 入口包装函数，用户入口返回后由包装函数切回调度器。

这是协作式调度，普通阻塞系统调用会阻塞运行该调度器的 Windows 线程。当前汇编切换支持常规的 Windows x64 进程。跨切换边界的异常展开和启用硬件影子栈的进程超出支持范围。

调度循环和协程之间的控制流参考了 NtyCo 的设计。汇编和调度器按本课设要求独立实现。 [NtyCo](https://github.com/wangbojing/NtyCo) · [Windows x64 调用约定](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)
