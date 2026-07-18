# Syscall 流程
用户程序中调用 `syscall_*`（user/lib/syscall_lib.c）：一句话，调用 `msyscall` 函数
↓  
调用 `msyscall` (user/liv/syscall_wrap. S)：调用 `syscall` 函数，`jr ra` 返回
↓  
进入异常处理（内核态）
	↓  
	`exc_gen_entry` (kern/entry. S)：SAVE_ALL，陷入内核态，分发异常
	↓  
	8 号异常 `handle_sys` 处理函数 `do_syscall`：1. epc+4 使得返回用户态之后执行 `msyscall` 的下一条 `jr ra` 指令  2. 获得参数，调用 `syscall[sysno](arg1, arg2,..., arg5)` 内核中具体的系统调用函数
	↓  
	`sys_*` (kern/syscall_all.c) 具体处理函数
	├── `sys_putchar` 打印字符
	├── `sys_print_cons` 打印字符串
	├── `sys_cgetc` 获取输入
	├── `sys_panic` panic
	├── `sys_yield` 强制调度
	├── `sys_mem_alloc` 申请一个物理页面并于 va 映射
	├── `sys_mem_map` 将 `srcva` 对应物理页与 `dstva` 映射
	├── `sys_mem_unmap` 解除 `va` 与对应物理页的映射
	├── `sys_ipc_recv` 接受信息
	├── `sys_ipc_try_send` 尝试发送信息
	├── `sys_set_tlb_mod_entry` 设置进程的写时复制 cow 策略
	└── `sys_exofork` 为孩子分配一个进程 `env_alloc`

# IPC
将值/页面从一个进程传给另一个进程
`user/lib/ipc.c`
发送方 `ipc_send` ->调用 `syscall_ipc_try_send`
接收方 `ipc_recv` ->调用 `syscall_ipc_recv`
在 `env` 结构体中新增
-  `env_ipc_value` 进程传递的具体数值
- `env_ipc_from` 发送方进程 ID
- `env_ipc_recving` 接受状态，1：等待接受，0：不可接受
- `env_ipc_dstva` 接收到的页面需要与自身的哪个虚拟页面完成映射
- `env_ipc_perm` 传递的页面的权限为设置

# Fork
`fork` 函数(user/lib/fork.c)：创建子进程后两者同时往下进行，子进程返回 0，父进程返回子进程的 envid
- 创建进程调用 `syscall_exofork`
- 页面间调用 `duppage` 建立映射父子进程
COW 机制
写有 COW 位的页面时触发写时复制异常（异常位为 1）->异常处理函数 `do_tlb_mod` ->返回用户态函数 `cow_entry` 进行新页面分配并建立映射