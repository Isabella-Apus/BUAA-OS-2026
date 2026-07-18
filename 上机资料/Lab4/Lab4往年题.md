# 2023
## Exam
### 4-1 系统调用模板题
添加一个系统调用的步骤，以用户进程调用函数 `user_lib_func(u_int whom, u_int val, const void *srcva, u_int perm)` 过程，使用到系统调用 `syscall_func` 为例：
1. 在 `user/include/lib.h` 中添加：`void user_lib_func(u_int whom, u_int val, const void *srcva, u_int perm);` 和 `void syscall_func(u_int envid, u_int value, const void *srcva, u_int perm);`
2. 在 `user/lib/syscall_lib.c` 中添加
```c
void syscall_func(u_int envid, u_int value, const void *srcva, u_int perm) {
    msyscall(SYS_func, envid, value, srcva, perm);
}
```
3. 在 `user/lib` 中的使用 `user_lib_func` 函数的目标文件中编写实现该函数（注意该函数过程中会调用 `syscall_func` 函数）
4. 在 `include/syscall.h` 中的 `enum` 的 `MAX_SYSNO` 前面加上 `SYS_func,`
5. 在 `kern/syscall_all.c` 的 `void *syscall_table[MAX_SYSNO]` 的最后加上 `[SYS_func]=sys_func,`（注意最后有逗号）
6. 在 `kern/syscall_all.c` 的 `void *syscall_table[MAX_SYSNO]` 的前面具体编写实现函数
```c
int sys_func(u_int envid, u_int value, u_int srcva, u_int perm) {
	//......
}
```
---
题目：新增两个系统调用，第一个是 `void set_gid(u_int gid)` 函数调用 `syscall_set_gid(u_int gid)` 设置当前进程的 gid（在 env 结构体中新增一个 `u_int env_gid` 成员变量，在初始化 `env_alloc` 时把这个变量设为 0），第二个是 `int ipc_group_send(u_int whom, u_int val, const void *srcva, u_int perm)` 函数调用 `syscall_ipc_try_group_send(whom, val,srcva, perm)` 当相互通信的两个进程是一个 group 的时候（即 `gid` 相等）才能发消息，否则返回 `-E_IPC_NOT_GROUP`

---
`kern/syscall_all.c`
```c
void sys_set_gid(u_int gid) {
	curenv->env_gid = gid;
}

int sys_ipc_group_send(u_int whom, u_int val, u_int srcva, u_int perm) {
	struct Env *e;
	struct Page *p;

	if (srcva != 0 && is_illegal_va(srcva)) {
		return -E_INVAL;
	}

	try(envid2env(whom, &e, 0));

	if( e->env_ipc_recving != 1) {
		return -E_IPC_NOT_RECV;
	}

	if( e->env_gid != curenv->env_gid) {  //新增
		return -E_IPC_NOT_GROUP;
	}


	e->env_ipc_value = val;
	e->env_ipc_from = curenv->env_id;
	e->env_ipc_perm = PTE_V | perm;
	e->env_ipc_recving = 0;

	e->env_status = ENV_RUNNABLE;
	TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);

	if (srcva != 0) {
		if ((p = page_lookup(cur_pgdir, srcva, NULL)) == NULL) {
			return -E_INVAL;
		}

		return page_insert(e->env_pgdir, e->env_asid, p, e->env_ipc_dstva, e->env_ipc_perm);
	}
	return 0;
}
```
`user/lib/ipc.c`
```c
void set_gid(u_int gid) {
	    syscall_set_gid(gid);
}

int ipc_group_send(u_int whom, u_int val, const void *srcva, u_int perm) {
    int r;
    while ((r = syscall_ipc_try_group_send(whom, val, srcva, perm)) != 0) {
        if (r == -E_IPC_NOT_RECV) syscall_yield();
        if (r == -E_IPC_NOT_GROUP) return -E_IPC_NOT_GROUP;
    }
    return 0;
}
```
### 4-2 
信号量 Barrier 的实现（N 个进程需要同步，前 N-1 个到达 Barrier 的进程都需要先阻塞，第 N 个到达后触发 Barrier 释放，把所有进程都重新变成 `ENV_RUNNABLE`），barrier 通过结构体 `struct Barrier` 实现，在虚拟地址 `BARRIER_VA` 后面分配结构体。通过两个系统调用 `system_barrier_alloc` （分配并初始化 barrier）和 `system_barrier_wait`（让进程等待）
这里的 Barrier 是由父进程进行初始化，所有阻塞的进程都是该父进程的子进程（由该父进程 fork 出来）每个子进程会调用 `barrier_wait`

---
在 `include/env.h` 中 env 结构体加一行 `int env_barrier_no`
`kern/syscall_all.c`
```c
struct Barrier{
	u_int envids[100];
	u_int nums;
	u_int n;
}barriers[1000] = {0};
static int now_barrier = 0;

void sys_barrier_alloc(int n){
	curenv->env_barrier_no = now_barrier;
	barriers[now_barrier].n = n;
	barriers[now_barrier].nums = 0;
	now_barrier++;
}

int sys_barrier_wait(){
	struct Barrier b = barriers[curenv->env_barrier_no];
	if(b.nums + 1 == b.n){
		for(int i=0; i<b.nums; i++){
			struct Env *e;
			envid2env(b.envids[i], &e, 0);
			e->env_status = ENV_RUNNABLE;
			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
		}
	}else{
		b.envids[b.nums++] = curenv->env_id;
		curenv->env_status = ENV_NOT_RUNNABLE;
		TAILQ_REMOVE(&env_sched_list, curenv, env_sched_link);
		((struct Trapframe *)KSTACKTOP - 1)->regs[2] = 0;
		schedule(1);
	}
}
```
`/user/lib/ipc.c`
```c
void barrier_alloc(int n) {
	syscall_barrier_alloc(n);

}

void barrier_wait(void) {
	int r = syscall_barrier_wait();
}
```
## Extra
### 4-1 Broadcast
现在你需要仿照 `ipc_send` 函数在 `user/lib/ipc.c` 中实现 `ipc_broadcast` 函数，使得调用 `ipc_broadcast` 可以使当前进程向其后代进程（也即当前广播进程的子进程、子进程的子进程、子进程的子进程的子进程…以此类推）发起广播消息，等待其后代进程进入接收状态时，开始实际发送。若进程的控制块中的 `env_id` 和进程的控制块中的 `env_parent_id` 相等，则进程为进程的子进程。
需要完成的新增函数如下
- `ipc_broadcast` 需要在 `user/lib/ipc.c` 新增：`void ipc_broadcast(u_int val, void *srcva, u_int perm);` 参数：`val`：进程广播传递的具体数值，与 `ipc_send` 函数中的定义相同，`srcva`：进程广播发送页的对应用户虚地址，与 `ipc_send` 函数中的定义相同。`perm`：传递的页面的权限位设置，与 `ipc_send` 函数中的定义相同。
两种实现思路：
- 可以实现 `syscall_ipc_try_broadcast` 系统调用，使其行为类似于 `syscall_ipc_try_send` ，但尝试发送给当前进程的所有后代进程。
- 也可以尝试在用户空间 `ipc_broadcast` 中利用 `envs` 实现相关行为

---
方法一：`kern/syscall_all.c`
```c
extern struct Env envs[NENV]; //注意要从外部引入envs数组才能使用，或者要使用envs+ENVX(syscall_getenvid())
int sys_ipc_try_broadcast(u_int calue, void *srcva, u_int perm){
	struct Env *e;
	struct Page *p;
	if(srcva != 0 && is_illegal_va(srcva)){
		return -E_INVAL;
	}
	//遍历envs找到后代进程
	int signal[NENV] = {0};
	u_int queue[NENV];
	u_int head=0,tail=0;
	signal[curenv->envid]=1;
	queue[tail++]=curenv->envid;
	while(head<tail){
		u_int parent_idx=queue[head++];
		for(u_int i=0; i<NENV; i++){
			if(signal[i]==0 && envs[i].env_parent_id == envs[parent_idx].env_id){
				signal[i] = 1;
				queue[tail++] = i;
			}
		}
	}
	
	for(u_int i=0; i<NENV; i++){
		if(signal[i] == 1){
			e=&(envs[i]);
			if(e->env_ipc_recving == 0){
				return -E_IPC_NOT_RECV;
			}
			e->env_ipc_value = value;
			e->env_ipc_from = curenv->env_id;
			e->env_ipc_perm = PTE_V | perm;
			e->env_status = ENV_RUNNABLE;
			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
			if(srcva != 0){
				p = page_lookup(curenv->env_pgdir, srcva, NULL);
				if(p==NULL)return -E_INVAL;
				if(page_insert(e->env_pgdir, e->env_asid, p, e->env_ipc_dstva, perm)!=0){
					return -E_INVAL;
				}
			}
		}
	}
	return 0;
}
```
方法二：`user/lib/ipc.c`
```c
void ipc_boardcast(u_int val, void *srcva, u_int perm){
	int flag;
	int signal[NENV] = {0};
	for(u_int i=0;i<NENV;i++){
		if(envs[i].env_status == ENV_FREE){
			continue;
		}
		if(envs[i].env_parent_id == env->env_id){  //env是当前进程
			signal[i]=1;
		}
	}
	//找后代的第二种方式
	do{
		flag=0;
		for(u_int i=0;i<NENV;i++){
			if(!signal[i]){
				continue;
			}
			
			for(u_int j=0;j<NENV;j++){
				if(signal[j])continue;
				if(envs[j].env_status == ENV_FREE){
					continue;
				}
				if(envs[j].env_parent_id == envs[i].env_id){
					signal[j]=1;
					flag = 1;
				}
			}
		}
	}while(changed);
	
	for(u_int i=0;i<NENV;i++){
		if(!signal[i])continue;
		while((r=syscall_ipc_try_send(envs[i].env_id, val, srcva, perm))==-E_IPC_NOT_RECV){
			syscall_yield();
		}
		user_assert(r == 0);
	}
}
```
### 4-2 信号量机制实现
实现一组信号量相关系统调用，用于进程间同步。

要求内核维护 10个信号量对象，每个信号量包含当前值、创建者、阻塞队列等信息。用户进程可以创建信号量 `system_sem_init`、申请信号量 `system_sem_wait`、释放信号量 `system_sem_post`、查询信号量值 `system_sem_getvalue`。

当进程调用 wait 操作时：
如果信号量值大于 0，则将信号量值减 1，进程继续运行；
如果信号量值等于 0，则当前进程阻塞，加入该信号量的等待队列，并从调度队列中移除。

当进程调用 post 操作时：
信号量值加 1；
如果存在阻塞进程，则唤醒其中一个阻塞进程，将其重新加入调度队列，同时将信号量值减 1，相当于把资源直接交给被唤醒的进程。

此外，信号量可以设置权限检查参数 checkperm。若 checkperm 开启，则只有信号量创建者及其后代进程可以访问该信号量

---
`/kern/syscall_all.c`
```c
struct Sem{
	int value;
	int checkperm;
	struct Env *creator;
	u_int blocks[500];
	int top;
} sems[10];

int sem_num = 0;
int sys_sem_init(int init_value, int checkperm){
	int sem_id = sem_num++;
	if(sem_id >= 10) return -E_NO_SEM;
	sems[sem_id].value = init_value;
	sems[sem_id].checkperm = checkperm;
	sems[sem_id].creator = curenv;
	sems[sem_id].top = -1;
	return sem_id;
}

//辅助函数，检测是否有继承关系
int is_father(u_int fa_envid,u_int ch_envid){
	while(ch_envid != 0){
		if(fa_envid == ch_envid){
			return 1;
		}
		struct Env* env;
		envid2env(ch_envid, &env, 0);
		ch_envid = env->env_parent_id;
	}
	return 0;
}

int sys_sem_wait(int sem_id){
	if(sem_id < 0 || sem_id >= sem_num)return -E_NO_SEM;
	if(sems[sem_id].checkperm && is_father(sems[sem_id].cretor->env_id,curenv->env_id)){
		return -E_NO_SEM;
	}
	
	if(sems[sem_id].value > 0){
		sems[sem_id].value--;
		return 0;
	} else if(sems[sem_id].value == 0){
		sems[sem_id].blocks[++sems[sem_id].top] = curenv->env_id;
		curenv->env_status = ENV_NOT_RUNNABLE;
		TAILQ_REMOVE(&env_sched_list, curenv, env_sched_link);
		((struct Trapframe *)KSTACKTOP - 1)->regs[2] = 0;
		schedule(1);
	}
	return 0;
}

int sys_sem_post(int sem_id){
	if(sem_id < 0 || sem_id >= sem_num) return -E_NO_SEM;
	if(sems[sem_id].checkperm && is_father(sems[sem_id].cretor->env_id,curenv->env_id)){
		return -E_NO_SEM;
	}
	sems[sem_id].value++;
	if(sems[sem_id].top >= 0){
		u_int envid = sems[sem_id].blocks[sems[sem_id].top--];
		struct Env *e;
		envid2env(envid, &e, 0);
		sems[sem_id].value--;
		e->env_status = ENV_RUNNABLE;
		TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
	}
	return 0;
}

int sys_sem_getvalue(int sem_id){
	if(sem_id < 0 || sem_id >= sem_num) return -E_NO_SEM;
	if(sems[sem_id].checkperm && is_father(sems[sem_id].cretor->env_id,curenv->env_id)){
		return -E_NO_SEM;
	}
	return sems[sem_id].value;
}
```
在用户态中使用信号量函数
`user/lib/ipc.c`
```c
char sem_names[1000][1000];

int sem_init(const char *name, int init_value, int checkperm){
	int sem_id = syscall_sem_init(init_value, checkperm);
	strcpy(sem_names[sem_id], name);
	return sem_id;
}

int sem_wait(int sem_id){
	return syscall_sem_wait(sem_id);
}

int sem_post(int sem_id){
	return syscall_sem_post(sem_id);
}

int sem_getvalue(int sem_id){
	return syscall_sem_getvalue(sem_id);
}

int sem_getid(const char *name){
	for(int i=0; i<20; i++){
		if(strcmp(sem_names[i], name) == 0 && sem_getvalue(i) != -E_NO_SEM){
			return i;
		}
	}
	return -E_NO_SEM;
}
```
# 2024
## Exam
### 4-1 系统调用
通过系统调用方式实现信号量机制，其中信号量等待用的是和接受消息一样的循环问询方式
一共有 15 个信号量
`sys_sem_open(int sem_id, int n)` 指定信号量的编号 `sem_id`，检查 `sem_id` 是否在范围内，且为空，是则标记有效，并将值 n 写到信号量数组中
`sys_sem_wait(int sem_id)` 等待机制，检查 `sem_id` 是否有效，如果信号量值为 0 则返回 0（即等待），否则返回当前信号量值并将信号量值减一
`sys_sem_post(int sem_id)` 释放机制，检查 `sem_id` 是否有效，有效则信号量值加一，返回 0
`sys_sem_kill(int sem_id)` 删除信号量，检查 `sem_id` 是否有效，并将其设置为无效
设置错误返回值为 `#define E_SEM_NOT_OPEN 14`

---
`/user/lib/ipc.c`
```c
void sem_open(int sem_id, int n) {
	syscall_sem_open(sem_id, n);
}

int sem_wait(int sem_id) {
	int r;
	// Lab 4-1-Exam: Your code here. (1/9)
	// Implement process blocking
	while ((r = syscall_sem_wait(sem_id)) == 0) {
		syscall_yield();
	}
	if (r == -E_SEM_NOT_OPEN) return r;
	return 0;
}

int sem_post(int sem_id) {
	return syscall_sem_post(sem_id);
}

int sem_kill(int sem_id) {
	return syscall_sem_kill(sem_id);
}
```
`user/lib/syscall_lib.c`
```c
void syscall_sem_open(int sem_id, int n) {
	// Lab 4-1-Exam: Your code here. (2/9)
	msyscall(SYS_sem_open, sem_id, n);
}

int syscall_sem_wait(int sem_id) {
	// Lab 4-1-Exam: Your code here. (3/9)
	return msyscall(SYS_sem_wait, sem_id);
}

int syscall_sem_post(int sem_id) {
	// Lab 4-1-Exam: Your code here. (4/9)
	return msyscall(SYS_sem_post, sem_id);
}

int syscall_sem_kill(int sem_id) {
	// Lab 4-1-Exam: Your code here. (5/9)
	return msyscall(SYS_sem_kill, sem_id);
}
```
`kern/syscall_all.c`
```c
void sys_sem_open(int sem_id, int n) {
	// Lab 4-1-Exam: Your code here. (6/9)
	if (sem_id >= 0 && sem_id < 15 && !sems_valid[sem_id]) {
		sems_valid[sem_id] = 1;
		sems[sem_id] = n;
	}
}

int sys_sem_wait(int sem_id) {
	// Lab 4-1-Exam: Your code here. (7/9)
	if (sem_id < 0 || sem_id >= 15 || !sems_valid[sem_id]) {
		return -E_SEM_NOT_OPEN;
	}
	if (sems[sem_id] == 0) {
		return 0;
	}
	sems[sem_id]--;
	return sems[sem_id] + 1;
}

int sys_sem_post(int sem_id) {
	// Lab 4-1-Exam: Your code here. (8/9)
	if (sem_id < 0 || sem_id >= 15 || !sems_valid[sem_id]) {
                 return -E_SEM_NOT_OPEN;
        }
	sems[sem_id]++;
	return 0;
}

int sys_sem_kill(int sem_id) {
	// Lab 4-1-Exam: Your code here. (9/9)
	if (sem_id < 0 || sem_id >= 15 || !sems_valid[sem_id]) {
		return -E_SEM_NOT_OPEN;
	}
	sems_valid[sem_id] = 0;
	return 0;
}
```
### 4-2 进程通信
在子进程执行系统调用之前，将系统调用号信息发送给父进程，然后父进程接收系统调用号信息并执行相应操作
新增 `straced` 变量，在 fork 时设置为 0
-  `strace_send(int sysno)` 子进程向父进程发送系统调用号，先检查系统调用号是否需要报告（代码已给）如果开启了追踪（straced 不为 0）：先设置不可追踪，通过 `ipc_send` 将 `sysno` 发送给父进程，阻塞当前进程，恢复可追踪
-  `strace_recv()` 父进程一直在等待子进程发送消息，当收到子进程发送的消息后，通过 `strace_barrier` 确保子进程都进入了不可调度状态，父进程调用 `recv_sysno` 记录其系统调用号，最后再把子进程恢复调度，直到子进程将要调用 `system_env_destroy` 时记录完后父进程再退出整个循环
注意要防止递归追踪

---
```c
#include <lib.h>

void strace_barrier(u_int env_id) {
	int straced_bak = straced;
	straced = 0;
	while (envs[ENVX(env_id)].env_status == ENV_RUNNABLE) {
		syscall_yield();
	}
	straced = straced_bak;
}

void strace_send(int sysno) {
	if (!((SYS_putchar <= sysno && sysno <= SYS_set_tlb_mod_entry) ||
	      (SYS_exofork <= sysno && sysno <= SYS_panic)) ||
	    sysno == SYS_set_trapframe) {
		return;
	}

	// Your code here. (1/2)
	if (straced != 0) {
		straced = 0;
		struct Env *child = envs + ENVX(syscall_getenvid());
		u_int parent = child->env_parent_id;
		ipc_send(parent, sysno, NULL, 0);
		syscall_set_env_status(0, ENV_NOT_RUNNABLE);
		straced = 1;
	}
}

void strace_recv() {
	// Your code here. (2/2)
	int flag = 1;
	u_int child;
	int sysno;
	while (flag) {
		if ((sysno = ipc_recv(&child, NULL, NULL)) == SYS_env_destroy) {
			flag = 0;
		}
		strace_barrier(child);
		recv_sysno(child, sysno);
		syscall_set_env_status(child, ENV_RUNNABLE);
	}
}
```
## Extra
### 4-1 
实现一个消息队列，发消息的进程往里边放信息，获取消息的进程从里边取信息
在 env 结构体中新增一个消息队列，有消息队列待获取的值，从谁来的，权限位（同 IPC）
`/include/env.h`
```c
	struct Msg_list env_msg_list;
	u_int env_msg_value;
	u_int env_msg_from;
	u_int env_msg_perm;
```
辅助函数： `/include/msg.h`
```c
#ifndef _MSG_H_
#define _MSG_H_

#include <mmu.h>
#include <queue.h>

// Lab 4-1 Extra
#define LOG2NMSG 5
#define NMSG (1 << LOG2NMSG)
#define MSGX(msgid) ((msgid) & (NMSG - 1))

/* define the status of Msg block */
enum {
	MSG_FREE, // free Msg
	MSG_SENT, // message has been sent but has not been received
	MSG_RECV, // message has been received
};

// Control block of a message.
struct Msg {
	TAILQ_ENTRY(Msg) msg_link;

	u_int msg_tier;
	u_int msg_status;
	u_int msg_value;
	u_int msg_from;
	u_int msg_perm;
	struct Page *msg_page;
};

TAILQ_HEAD(Msg_list, Msg);

extern struct Msg msgs[];
extern struct Msg_list msg_free_list;

void msg_init(void);
u_int msg2id(struct Msg *m);

#endif // !_MSG_H_
```
`/kern/msg.c`
```c
#include <env.h>

struct Msg msgs[NMSG];
struct Msg_list msg_free_list;

void msg_init(void) {
	int i;
	TAILQ_INIT(&msg_free_list);
	for (i = 0; i < NMSG; i++) {
		msgs[i].msg_status = MSG_FREE;
		TAILQ_INSERT_TAIL(&msg_free_list, &msgs[i], msg_link);
	}
}

inline u_int msg2id(struct Msg *m) {
	return (m->msg_tier) * NMSG + (m - msgs);
}
```
新增三个系统调用：
- `sys_msg_send(u_int envid, u_int value, u_int srcva, u_int perm)` 从 `msg_free_list` 中取一个空的 msg 块，把状态标记为 `MSG_SENT`，且每次调用该块的时候都将其层级+1（用来设置 `msgid`）设置其来源 `msg_from`，传递的值 `msg_value`，权限位 `msg_perm`，设置传送的页面 `msg_page`（若 `srcva` 不为 0，将 `msg_page` 设为该页面，并且增加该物理页面的引用次数），将该 msg 块插入到 envid 对应的 env 块的 ` env_msg_list ` 共享消息队列中，最后返回该 msg 块的 id
- `sys_msg_recv(u_int dstva)` 接受消息，从当前进程块的 `env_msg_list` 取出一个 msg 块，如果有页面要写入且传入的 dstva 不为 0，则将 dstva 与该页面建立映射，并释放其与 `msg_page` 的映射（保证了该物理页面的 `pp_ref` 是正常的，且在传递信息位置的页面不能因为被其他页面释放而导致 free 掉），若有页面要写入但是 dstva 为 0 则直接释放其与 `msg_page` 的映射。将当前进程的各个值 `env_msg_*` 与消息块的 `msg_*` 对齐，将该消息块设置为 `MSG_RECV` 并插入空闲链表 `msg_free_list` 中
- `sys_msg_status(u_int msgid)` 获取 msgs 中第 msgid 个块，记录该块的 id，若该块的 id 等于 msgid 则返回其状态，如果该块的 id 大于 msgid （说明当前该块的版本已经比传入的 msgid 要新）则返回 MSG_RECV，否则返回 `-E_INVAL`
---
```c
int sys_msg_send(u_int envid, u_int value, u_int srcva, u_int perm) {
	struct Env *e;
	struct Page *p;
	struct Msg *m;

	if (srcva != 0 && is_illegal_va(srcva)) {
		return -E_INVAL;
	}
	try(envid2env(envid, &e, 0));
	if (TAILQ_EMPTY(&msg_free_list)) {
		return -E_NO_MSG;
	}

	/* Your Code Here (1/3) */
	m = TAILQ_FIRST(&msg_free_list);
	m->msg_tier++;
	m->msg_status = MSG_SENT;
	TAILQ_REMOVE(&msg_free_list, m, msg_link);
	m->msg_from = curenv->env_id;
	m->msg_value = value;
	m->msg_perm = PTE_V | perm;
	if (srcva != 0) {
		p = page_lookup(curenv->env_pgdir, srcva, NULL);
		if (p == NULL) {
			return -E_INVAL;
		}
		p->pp_ref++;
		m->msg_page = p;
	} else {
		m->msg_page = NULL;
	}
	TAILQ_INSERT_TAIL(&(e->env_msg_list), m, msg_link);
	return msg2id(m);

}

int sys_msg_recv(u_int dstva) {
	struct Msg *m;
	struct Page *p;

	if (dstva != 0 && is_illegal_va(dstva)) {
		return -E_INVAL;
	}
	if (TAILQ_EMPTY(&curenv->env_msg_list)) {
		return -E_NO_MSG;
	}

	/* Your Code Here (2/3) */
	m = TAILQ_FIRST(&(curenv->env_msg_list));
	TAILQ_REMOVE(&(curenv->env_msg_list), m, msg_link);
	if (m->msg_page != NULL && dstva != 0) {
		p = m->msg_page;
		try(page_insert(curenv->env_pgdir, curenv->env_asid, p, dstva, m->msg_perm));
		page_decref(p);
	} else if (m->msg_page != NULL) {
		page_decref(m->msg_page);
	}

	curenv->env_msg_value = m->msg_value;
	curenv->env_msg_from = m->msg_from;
	curenv->env_msg_perm = m->msg_perm;

	m->msg_status = MSG_RECV;
	TAILQ_INSERT_TAIL(&msg_free_list, m, msg_link);
	return 0;
}

int sys_msg_status(u_int msgid) {
	struct Msg *m;

	/* Your Code Here (3/3) */
	m = &msgs[MSGX(msgid)];
	u_int id = msg2id(m);
	if (id == msgid) {
		return m->msg_status;
	} else if (id > msgid) {
		return MSG_RECV;
	} else {
		return -E_INVAL;
	}
}
```
### 4-2 
实现轻量级进程的创建，功能上和 `fork` 函数类似，但是父进程和子进程完全共享内存
-  `sys_clone` 系统调用检测与该进程共享的进程是否超过 64 个（通过页目录共享查询），调用 `env_clone` 复制，并设置其 `env_tf`，将其设置为可运行状态，返回子进程其 `env_id`
- `env_clone` 直接继承父进程的相应字段，而不用再重新分配
- 修改 `env_free` 的实现，确保只有当该页目录的引用次数为 1 时才释放，否则只是 `page_decref` 减少引用次数

---
`kern/syscall_all.c`
```c
int sys_clone(void *func, void *child_stack) {
	struct Page *p = pa2page(PADDR(curenv->env_pgdir));
	if (p->pp_ref >= 64) {
		return -E_ACT_ENV_NUM_EXCEED;
	}
	struct Env *e;
	try(env_clone(&e, curenv->env_id));
	e->env_tf = curenv->env_tf;
	(e->env_tf).regs[29] = child_stack;
	(e->env_tf).cp0_epc = func;
	e->env_status = ENV_RUNNABLE;
	TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
	return e->env_id;
}
```
`kern/env.c`
```c
int env_clone(struct Env **new, u_int parent_id) {
	int r;
	struct Env *e;

	if (LIST_EMPTY(&env_free_list)) {
		return -E_NO_FREE_ENV;
	}
	e = LIST_FIRST(&env_free_list);

	e->env_user_tlb_mod_entry = 0;
	e->env_runs = 0;
	e->env_id = mkenvid(e);
	e->env_parent_id = parent_id;

	struct Env *parent = envs + ENVX(parent_id);
	e->env_pgdir = parent->env_pgdir;
	struct Page *p = pa2page(PADDR(e->env_pgdir));
	p->pp_ref++;
	e->env_asid = parent->env_asid;

	e->env_tf.cp0_status = STATUS_IM7 | STATUS_IE | STATUS_EXL | STATUS_UM;
	e->env_tf.regs[29] = USTACKTOP - sizeof(int) - sizeof(char **);

	LIST_REMOVE(e, env_link);

	*new = e;
	return 0;
}
```
# 2025
## Exam
### 1. 新增系统调用
你需要添加一个系统调用，`sys_get_ppid`，返回当前进程的父进程的 `env_id`，如果当前进程没有父进程，返回 0 即可。
实现参考：
在 `include/syscall.h` 中新增一个枚举值 `SYS_get_ppid`，注意，需要将它放在 `MAX_SYSNO` 之前！
在 `kern/syscall_all.c` 中增加一个系统调用实现 `int sys_get_ppid(void) { ... }`，并将其添加到 `syscall_table` 中。注意，实现函数的位置应该在系统调用表之前。
在 `user/include/lib.h` 中增加一个用户态的系统调用声明：`int syscall_get_parent_envid(void);`。
在 `user/lib/syscall_lib.c` 中增加它的具体实现，你可以通过 `msyscall` 发起系统调用。
 注意事项：
该系统调用在内核态与用户态的函数名并不完全一致，这没有关系，但是请确保用户态函数的名称为 `syscall_get_parent_envid`，以及枚举值 `SYS_get_ppid` 的名称，否则可能无法通过编译。
### 2. 新增页表项标志位
在 `include/mmu.h` 中，我们对页表进行了一个较为细致的刻画。在当前体系结构与系统实现下，我们仅使用了 6 位软件标志（Software Flag）的后两位（也即第 0 位 `PTE_COW` 与第 1 位 `PTE_LIBRARY`）现在我们再增加一项：
- `PTE_PROTECT`：第 2 位，有该位标记的页，在进行 `fork` 时，不应该被复制或映射给子进程（也即**子进程的页表中不应该有这一条目**）
测评数据保证，新增的标志位仅通过 `syscall_mem_alloc` 系统调用在用户态中引入。你在进行 `duppage` 时也可能需要操纵这些标志位。
 实现参考：
在 `include/mmu.h` 中增加新增标志位的宏定义：
`#define PTE_PROTECT  0x0004`
修改 `user/lib/fork.c` 中的 `duppage` 函数。在 `Step 1` 之后、`Step 2` 之前依次添加如下内容：
- 如果当前页被标记为 `PTE_PROTECT`，则**提前结束函数、不进行后续的任何操作**
---
`kern/syscall_all.c`
```c
u_int sys_getenvid(void) {
	return curenv->env_id;
}
```
`user/lib/fork.c`
```c
static void duppage(u_int envid, u_int vpn) {
	int r;
	u_int addr;
	u_int perm;
	/* Step 1: Get the permission of the page. */
	/* Hint: Use 'vpt' to find the page table entry. */
	/* Exercise 4.10: Your code here. (1/2) */
	addr = vpn << PGSHIFT;
	perm = vpt[vpn] & ((1 << PGSHIFT) - 1);
	if(perm & PTE_PROTECT){
		return;
	}
	/* Step 2: If the page is writable, and not shared with children, and not marked as COW yet,
	 * then map it as copy-on-write, both in the parent (0) and the child (envid). */
	/* Hint: The page should be first mapped to the child before remapped in the parent. (Why?)
	 */
	/* Exercise 4.10: Your code here. (2/2) */
	if((perm & PTE_D)==0 || (perm & PTE_LIBRARY) || (perm & PTE_COW)){
		if((r = syscall_mem_map(0, (void *)addr, envid, (void *)addr, perm))<0){
			user_panic("user panic mem map error: &d", r);
		}
	}else{
		if((r = syscall_mem_map(0, (void *)addr, envid, (void *)addr, (perm & ~PTE_D) | PTE_COW)) < 0){
			user_panic("user panic mem map error: %d", r);
		}
		if((r = syscall_mem_map(0, (void *)addr, 0, (void *)addr, (perm & ~PTE_D) | PTE_COW)) < 0){
			user_panic("user panic mem map error: %d", r);
		}
	}
}
```
## Extra
在 Lab 4 课下实验中，我们已经了解了系统调用机制，并且实现了一个简易的进程间通信（IPC）。但是这样的机制基于单页，并且限于双方进程，我们现在想要实现一个简易的共享内存（Shared Memory，简记为 SHM），能够实现**多进程间**的**不定页数**通信。
为了实现这一点，我们需要在**内核态**维护一个数据结构 `struct Shm`，用来维护“一块**共享内存**”，其各个成员如下：
```c
struct Shm { 	
	u_int npage; 	
	struct Page *pages[N_SHM_PAGE]; 	
	u_int open; 
};
```
其中：
- `npage` 表示共享内存总共的页数，在我们的测试中被限制为 `[1, N_SHM_PAGE] = [1, 8]`
- `pages` 为用于共享的**物理页面**，通过将**不同进程的虚拟地址**映射到相同的物理页面，可以实现内存共享
- `open` 用于维护这一块共享内存的状态，`open != 0` 表示其已经被分配
在我们的测试中，限制共享内存的数量为 `N_SHM = 8` 个，使用**内核数组**维护。**数组索引即为它们各自的编号**。

系统调用约定：
你需要实现下列系统调用，它们的定义与功能如下：
1. `int sys_shm_new(u_int npage)`
申请总大小为 `npage` 个页面的共享内存。在申请时，首先找到一个**编号最小的**，未被分配的（`open = 0`）的共享内存，并使用 `page_alloc` 函数申请 `npage` 个页面，进行必要的操作后，记录在 `pages` 数组中。
如果找不到这样可用的共享内存，返回 `-E_SHM_INVALID` 而无需申请页面。如果在申请页面时，空闲页面不足，返回 `-E_NO_MEM`。在这个过程中，请避免造成内存泄漏（也即，当发现分配失败时，你需要释放已经分配的页面）。
正确执行后，返回共享内存的编号（数组下标）。
2. `int sys_shm_bind(int key, u_int va, u_int perm)`
将虚拟地址 `va`（保证按页对齐） 作为共享内存的起始地址，映射到编号为 `key` 的共享内存中。你需要将虚拟地址范围 `[va, va + npage * PAGE_SIZE)` **依次映射到**共享内存的 `npage` 个物理页面上。
如果对应的共享内存未被分配（`open = 0`），则返回 `-E_SHM_NOT_OPEN`。否则，返回 0 即可。
3. `int sys_shm_unbind(int key, u_int va)`
将虚拟地址范围 `[va, va + npage * PAGE_SIZE)` **解除映射**（`va` 保证按页对齐）。简单起见，这里的实现不需要关心这些虚拟地址是否真的被映射到共享内存之中，使用 `page_remove` 函数移除映射即可。
如果 `key` 对应的共享内存未被分配（`open = 0`），返回 `-E_SHM_NOT_OPEN`。否则，返回 0 即可。
4. `int sys_shm_free(int key)`
将 `key` 对应的共享内存注销（将 `open` 设为 0），并对页面进行必要的操作，将它们释放。
如果该共享内存原本未被分配，返回 `-E_SHM_NOT_OPEN`。否则，返回 0 即可。
测试数据保证在调用 `sys_shm_free` 前，全部的映射都已经被 `unbind` 了。

 注意事项
1. 测试数据保证，**如果一个进程存在一个绑定了共享内存的页面时，则不会进行 `fork`**，因为此时的行为没有在题面中给出定义。你不需要考虑这种情形。
2. 你的实现要能够支持**同一个进程不同地址间**的共享，同一个进程的不同地址也可以被映射到同一个物理页面上，但测试数据保证，同一个进程的某一虚拟地址不会被多次绑定。你不需要维护虚拟地址与共享内存的关系，仅需要实现系统调用的功能即可。
3. 对于某个共享内存的页面，可能被绑定多个进程，然后被全部解除绑定，此时，你应该保证这些物理页面**仍可以进行新的绑定操作**。**提示：你可以通过在创建共享内存时，增加页面的 `pp_ref` 记录，并在销毁共享内存时使用 `page_decref` 函数释放页面。**
4. 测试数据保证，共享页面中的内存仅作为数组进行访问，而不会存放代码段、栈数据等特殊内容。
5. 测试程序会**使用 IPC 机制进行进程间的同步**。

 题目要求
`user/lib/shm.c` 与 `include/shm.h` 的内容已在初始化分支时向仓库中添加，你可以查看它们的具体内容。

```c
// include/shm.h 
#ifndef _SHM_H_ 
#define _SHM_H_  

#include <mmu.h> 
#include <types.h>  
#define N_SHM_PAGE 8 
#define N_SHM 8  
struct Shm { 	
	u_int npage;
 	struct Page *pages[N_SHM_PAGE]; 	
 	u_int open; 
 };  
 #endif
```

```c
// user/lib/shm.c
 #include <lib.h> 
 #include <mmu.h>  
 int shm_new(u_int npage) {
  	return syscall_shm_new(npage); 
}  
int shm_bind(u_int key, void *va) {
 	return syscall_shm_bind(key, (u_int)va, PTE_D); 
}  
int shm_unbind(u_int key, void *va) {
 	return syscall_shm_unbind(key, (u_int)va); 
}  
int shm_free(u_int key) {
 	return syscall_shm_free(key); 
}
``` 
此外，你可以按照下面的步骤进行：
1. 在 `include/error.h` 中，添加下列宏：
```
#define E_SHM_INVALID 14 
#define E_SHM_NOT_OPEN 15
```
2. 在 `user/include/lib.h` 中，添加下列系统调用的用户态封装，以及库函数声明：

```c
// syscalls 
int syscall_shm_new(u_int npage); 
int syscall_shm_bind(int key, u_int va, u_int perm); 
int syscall_shm_unbind(int key, u_int va); 
int syscall_shm_free(int key);  

// shm.c 
int shm_new(u_int npage); 
int shm_bind(u_int key, void *va); 
int shm_unbind(u_int key, void *va); 
int shm_free(u_int key);
```
3. 在 `include/syscall.h` 中，向 `enum` 中添加以下系统调用号。请注意新增系统调用号的位置，应当位于 `MAX_SYSNO` 之前；
```c
SYS_shm_new 
SYS_shm_bind 
SYS_shm_unbind 
SYS_shm_free
```
4. 在 `user/lib/syscall_lib.c` 中添加系统调用封装的具体实现，使用 `msyscall` 函数陷入内核：
```c
int syscall_shm_new(u_int npage) { 
	// Lab4-Extra: Your code here. (1/8) 
}  
int syscall_shm_bind(int key, u_int va, u_int perm) {
 	// Lab4-Extra: Your code here. (2/8) 
}  
int syscall_shm_unbind(int key, u_int va) { 	
	// Lab4-Extra: Your code here. (3/8) 
}  
int syscall_shm_free(int key) {
 	// Lab4-Extra: Your code here. (4/8) 
 }
```
5. 在 `kern/syscall_all.c` 中**引入相关的头文件**，定义表示共享内存的**内核数组**，并添加系统调用在内核中的实现函数。请保证函数的定义位于系统调用函数表 `void *syscall_table[MAX_SYSNO]` 之前

```c
#include <shm.h>  
// ... ...  
struct Shm shm_pool[N_SHM];  
int sys_shm_new(u_int npage) { 	
	if (npage == 0 || npage > N_SHM_PAGE) {
 		return -E_SHM_INVALID; 	
 	}  	
 	// Lab4-Extra: Your code here. (5/8)  	
 	return ??; 
 }  
int sys_shm_bind(int key, u_int va, u_int perm) { 	
 	if (key < 0 || key >= N_SHM) { 		
 		return -E_SHM_INVALID; 	
 	}  	
 	// Lab4-Extra: Your code here. (6/8)  	
 	return ??;
 }  
int sys_shm_unbind(int key, u_int va) { 	
 	if (key < 0 || key >= N_SHM) {
  		return -E_SHM_INVALID; 	
  	}  	
  	// Lab4-Extra: Your code here. (7/8)
  	return ??; 
}  
int sys_shm_free(int key) {
 	if (key < 0 || key >= N_SHM) {
  		return -E_SHM_INVALID; 	
  	}  	
  	// Lab4-Extra: Your code here. (8/8)
  	return ??; 
}
```

6. 在 `kern/syscall_all.c` 中的 `void *syscall_table[MAX_SYSNO]` 系统调用函数表中，为步骤 3 中添加的系统调用号添加对应的内核函数指针。

```
[SYS_shm_new] = sys_shm_new 
[SYS_shm_bind] = sys_shm_bind 
[SYS_shm_unbind] = sys_shm_unbind 
[SYS_shm_free] = sys_shm_free
```
---
`user/lib/syscall_lib.c`
```c
int syscall_shm_new(u_int npage){
	return msyscall(SYS_shm_new, npage);
}
int syscall_shm_bind(int key, u_int va, u_int perm){
	return msyscall(SYS_shm_bind,key,va,perm);
}
int syscall_shm_unbind(int key, u_int va){
	return msyscall(SYS_shm_unbind,key,va);
}
int syscall_shm_free(int key){
	return msyscall(SYS_shm_free,key);
}
```
`kern/sysvall_all.c`
```c
extern struct Env *curenv;
struct Shm shm_pool[N_SHM];
int sys_shm_new(u_int npage) {
	if (npage == 0 || npage > N_SHM_PAGE) {
		return -E_SHM_INVALID;
	}
	// Lab4-Extra: Your code here. (5/8)
	int num=-1;
	for(int i=0; i<N_SHM; i++){
		if(shm_pool[i].open == 0){
			num = i;
			break;
		}
	}
	if(num == -1){
		return -E_SHM_INVALID;
	}
	struct Page * pp; 
	for(int i=0;i<npage;i++){
		if(page_alloc(&pp)<0){ 
			for(int j=0;j<i;j++){ //注意这里要防止内存泄露
				page_decref(shm_pool[num].pages[j]);
			}
			return -E_NO_MEM;
		}
		pp->pp_ref++;
		shm_pool[num].pages[i] = pp;
	}
	shm_pool[num].npage = npage; //注意要在所有异常检测完之后再设置状态
	shm_pool[num].open = 1;
	return num;
}
int sys_shm_bind(int key, u_int va, u_int perm) {
	if (key < 0 || key >= N_SHM) {
		return -E_SHM_INVALID;
	}
	// Lab4-Extra: Your code here. (6/8)
	if(shm_pool[key].open == 0){
		return -E_SHM_NOT_OPEN;
	}
	for(int i=0;i<shm_pool[key].npage; i++){
		page_insert(curenv->env_pgdir, curenv->env_asid, shm_pool[key].pages[i], va+i*PAGE_SIZE, perm);
	}
	return 0;
}
int sys_shm_unbind(int key, u_int va) {
	if (key < 0 || key >= N_SHM) {
		return -E_SHM_INVALID;
	}
	// Lab4-Extra: Your code here. (7/8)
	if(shm_pool[key].open == 0){
		return -E_SHM_NOT_OPEN;
	}
	for(int i=0; i<shm_pool[key].npage; i++){
		page_remove(curenv->env_pgdir, curenv->env_asid, va+i*PAGE_SIZE);
	}
	return 0;
}
int sys_shm_free(int key) {
	if (key < 0 || key >= N_SHM) {
		return -E_SHM_INVALID;
	}
	// Lab4-Extra: Your code here. (8/8)
	if(shm_pool[key].open == 0){
		return -E_SHM_NOT_OPEN;
	}
	for(int i=0;i<shm_pool[key].npage;i++){
		page_decref(shm_pool[key].pages[i]);
	}
	shm_pool[key].open = 0;
	return 0;
}
```
注意：要用 `page_decref` 来释放页面，而不是 `page_free`