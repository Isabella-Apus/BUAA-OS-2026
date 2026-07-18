# 2023
## Exam
实现一个基于用户公平性的进程调度算法。要求在原有 round-robin 调度的基础上，统计每个用户（一共 5 个用户，0-4）已经获得的 CPU 时间，每次调度时优先选择累计 CPU 时间最少(相同取 ID 最小)且仍有可运行进程的用户，再从该用户的可运行进程中选择一个运行，使 CPU 资源在不同用户之间尽可能公平分配。

---
`include/env.h` 中在 `struct Env` 中加入一行 `u_int env_user`

```c
void schedule(int yield){
	static int count=0;
	struct Env *e = curenv;
	static int user_time[5]={0};
	int has_env[5]={0};
	if(yield || count==0 || e==NULL || e->env_status!=ENV_RUNNABLE){
		if(e!=NULL && e->env_statue == ENV_RUNNABLE){
			TAILQ_REMOVE(&env_sched_list,e,env_sched_link);
			TAILQ_INSERT_TAIL(&env_sched_list,e,env_sched_link);
			user_time[e->env_user]+=e->env_pri;
		}
		e=TAILQ_FIRST(&env_sched_list);
		if(e==NULL){
			panic("schedule: no runnable envs\n");
		}
		
		int user_next=-1, min_time=100000000;
		struct Env *tmp;
		TAILQ_FOREACH(tmp, &env_sched_list,env_sched_link){
			has_env[tmp->env_user]=1;
		}
		for(int i=0;i<5;i++){
			if(!has_env[i] && user_time[i]<min_time){
				user_next=i;
				min_time=user_time[i];
			}
		}
		TAILQ_FOREACH(tmp, &env_sched_list, env_sched_link){
			if(tmp->env_user == user_next){
				e=tmp;
				break;
			}
		}
		count=e->env_pri;
	}
	count--;
	env_run(e);
}
```
## Extra
实现 12 号异常 Ov 的处理函数，add、sub、addi 的溢出异常，并且记录当前进程发生 ov 异常的次数
把 add 改成 addu， sub 改成 subu， addi 将异常现场中记录的 \$t 寄存值的值改为 \$s/2+imm/2 (这里/表示无符号整数除法)，EPC 的值改为 EPC+4

---
`include/env.h` 在 `struct Env` 结构体加一行 `u_int env_ov_cnt`
`kern/genex.S` 中加一行 `BUILD_HANDLER ov do_ov`
`kern/traps.c`
```c
#include <env.h>
#include <pmap.h>
#include <printk.h>
#include <trap.h>

extern void handle_int(void);
extern void handle_tlb(void);
extern void handle_sys(void);
extern void handle_mod(void);
extern void handle_reserved(void);
extern void handle_ov(void);  //新增外部引入

void (*exception_handlers[32])(void) = {
    [0 ... 31] = handle_reserved,
    [0] = handle_int,
    [2 ... 3] = handle_tlb,
    [12] = handle_ov,  //新增异常检测位
#if !defined(LAB) || LAB >= 4
    [1] = handle_mod,
    [8] = handle_sys,
#endif
};

/* Overview:
 *   The fallback handler when an unknown exception code is encountered.
 *   'genex.S' wraps this function in 'handle_reserved'.
 */
void do_reserved(struct Trapframe *tf) {
	print_tf(tf);
	panic("Unknown ExcCode %2d", (tf->cp0_cause >> 2) & 0x1f);
}

void do_ov(struct Trapframe *tf) {
	curenv->env_ov_cnt++;  //记录次数

	u_long va = tf->cp0_epc; //获取发生异常的指令所在的虚拟地址
	Pte *pte;
	page_lookup(curenv->env_pgdir,va,&pte);
	u_long pa = PTE_ADDR(*pte) | (va & 0xfff);
	u_long kva = KADDR(pa);
	//找到用户态的虚拟地址对应的物理地址，转化至kseg0区间对应的虚拟地址（内核虚拟地址）
	//u_long kva=KADDR(va2pa(curenv->env_pgdir, va) | (va & 0xfff));
	u_int *instr = (int *)kva;
	u_int opcode = (*instr >> 26) & 0x3f;
	u_int funct = *instr & 0x3f;
	u_int rs = (*instr >> 21) & 0x1f;
	u_int rt = (*instr >> 16) & 0x1f;
	u_int imm = *instr & 0xffff;
	if(opcode == 0){
		if(funct == 0x20){  //add指令
			printk("add ov handled\n");
			(*instr) = (*instr) | (0x1);
		}else if (funct == 0x22){
			printk("sub ov handled\n");
			(*instr) = (*instr) | (0x1);
		}
	}else if(opcode == 0x8){
		tf->cp0_epc+=4;
		tf->regs[rt] = tf->regs[rs]/(u_int)2 + imm/(u_int)2;  //无符号除法
	}
}
```
一些常用指令
```c
u_int *instr = (int *)kva;
u_int inst = *instr;

u_int opcode = (inst >> 26) & 0x3f;
u_int rs     = (inst >> 21) & 0x1f;
u_int rt     = (inst >> 16) & 0x1f;
u_int rd     = (inst >> 11) & 0x1f;
u_int shamt  = (inst >> 6)  & 0x1f;
u_int funct  = inst & 0x3f;
u_int imm = inst & 0xffff;
```
# 2024
## Exam
增加两个字段，`env_scheds` 代表该进程被选上 CPU 的次数（下一次调度是第几次调度），`env_clocks` 代表进程实际消耗的时钟数(通过 `CP0_COUNT` 计算)，`env_stat(struct Env *e, u_int *pri, u_int *scheds, u_int *runs, u_int *clocks)` 函数把 e 中的 pri，scheds，runs，clocks 读出来

---
在 `include/env.h` 中的 `struct Env` 结构体中加入 `u_int env_scheds` 和 `u_int env_clocks`，加入函数 `void env_stat(struct Env *e, u_int *pri, u_int *scheds, u_int *runs, u_int *clocks);`
在 `trap.h` 中的 `Trapframe` 结构体中加入 `unsigned long cp0_count`
补充完整 define，`CP0COUNT` 在 EPC 后面，在 SIZE 前面
```
#define TF_CP0COUNT ((TF_EPC)+4)
#define TF_SIZE 
```
在 `stackframe.h` 中的 `SAVE_ALL` 函数要保存一下 `CP0_COUNT`
```
mfc0	k0,CP0_COUNT
sw		k0,TF_CP0COUNT(sp)
```
在 `kern/env.c` 中
1. 初始化 `env_scheds`
```c
for (i = NENV-1 ; i>=0; i--){
	envs[i].env_status = ENV_FREE;
	envs[i].env_scheds =  1;  //新增
	LIST_INSERT_HEAD(&env_free_list, &envs[i], env_link);
}
```
2. `env_stat` 函数的编写
```c
void env_stat(struct Env *e, u_int *pri, u_int *scheds, u_int *runs, u_int *clocks){
	*pri = e->env_pri;
	*scheds = e->env_scheds;
	*runs = e->env_runs;
	*clokcs = e->env_tf.cp0_count;
}
```
在 `kern/sched.c` 中
1. 读出进入内核态时保存的 tf 的 `cp0_count`（这里在发生异常的时候会写到 `(struct Trapframe *)KSTACKTOP - 1)` 位置），增加 env_clocks 字段
2. 增加 `env_scheds` 字段
```c
void schedule(int yield) {
	static int count = 0; // remaining time slices of current env
	struct Env *e = curenv;
	if (curenv) {
		curenv->env_clocks += ((struct Trapframe *)KSTACKTOP - 1)->cp0_count;
	}   //新增
	count--;
	if (yield || !count || e == NULL || e->env_status != ENV_RUNNABLE) {
		if (e != NULL && e->env_status == ENV_RUNNABLE) {
			TAILQ_REMOVE(&env_sched_list, e, env_sched_link);
			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
			e->env_scheds++;  //新增
		}
		if (TAILQ_EMPTY(&env_sched_list)) {
			panic("schedule: no runnable envs");
		}
		e = TAILQ_FIRST(&env_sched_list);
		count = e->env_pri;
	}
	env_run(e);
}
```
## Extra
实现第 10 号异常 ri 的处理函数，当 opcode 为 0 时，funct 为 `0x3f` 时，按字节取 rs 和 rt 的最大值存到 rd 里，当 funct为 `0x3e` 时，如果 rs 和 rt 的值相等，则把 rs 和 rd 的值交换

---
`kern/genex.S` 中加一行 `BUILD_HANDLER ri do_ri`
```c
#include <env.h>
#include <pmap.h>
#include <printk.h>
#include <trap.h>

extern void handle_int(void);
extern void handle_tlb(void);
extern void handle_sys(void);
extern void handle_mod(void);
extern void handle_reserved(void);
extern void handle_ri(void);  //新增

void (*exception_handlers[32])(void) = {
    [0 ... 31] = handle_reserved,
    [0] = handle_int,
    [2 ... 3] = handle_tlb,
    [10] = handle_ri,  //新增
#if !defined(LAB) || LAB >= 4
    [1] = handle_mod,
    [8] = handle_sys,
#endif
};

/* Overview:
 *   The fallback handler when an unknown exception code is encountered.
 *   'genex.S' wraps this function in 'handle_reserved'.
 */
void do_reserved(struct Trapframe *tf) {
	print_tf(tf);
	panic("Unknown ExcCode %2d", (tf->cp0_cause >> 2) & 0x1f);
}

void do_ri(struct Trapframe *tf) {
	u_long va = tf->cp0_epc;
	Pte *pte;
	page_lookup(curenv->env_pgdir, va, &pte);
	u_long pa = PTE_ADDR(*pte) | (va & 0xfff);
	u_long kva = KADDR(pa);
	u_int *instr = (int *)kva;
	u_int code = (*instr) & (0x3ff);
	u_int *rs = &tf->regs[(*instr) >> 21 & (0x1f)];
	u_int *rt = &tf->regs[(*instr) >> 16 & (0x1f)];
	u_int *rd = &tf->regs[(*instr) >> 11 & (0x1f)];
	if (((*instr) >> 26) == 0) {
	if (code == 0x3f) {
		*rd = 0;
		for (int i = 0; i < 32; i += 8) {
		   u_int rs_i = *rs & (0xff << i);
		   u_int rt_i = *rt & (0xff << i);
		   if (rs_i < rt_i) {
		      *rd = *rd | rt_i;
		   } else {
		      *rd = *rd | rs_i;
		   }
		}
    } else if (code == 0x3e) {
		u_int tmp = *((u_int *)*rs);
		if (*((u_int *)*rs) == *rt) {
		   *((u_int *)*rs) = *rd;
		}
		*rd = tmp;
	}
	}
    tf->cp0_epc += 4;
}
```
# 2025
## Exam
实现最早截止时间优先算法（EDF）
### 调度规则
1. 新增的 EDF 算法与 MOS 原有的 RR 算法拥有**各自独立**的调度队列。EDF 调度队列中包含所有使用 `env_create_edf` 创建的进程，而 RR 调度队列（MOS 原有的调度队列）中包含所有使用 `env_create` 创建的进程。
2. 当时钟中断产生时，若 EDF 调度队列中存在尚未运行完当前周期的时间片的进程，则选取其中**截止时间最早**的进程调度。如果多个进程的截止时间相同，则选择 `env_id` **最小**的进程调度。    
3. 从 EDF 调度队列选取进程后，你仅需使其**运行一个时间片**，并在下个时钟中断产生时使用第二条规则，重新选择进程调度。本题中要实现的 EDF 调度算法不受 `yield` 参数和进程优先级的影响，只与进程的截止时间有关。    
4. 如果 EDF 调度队列为空，或其中的所有进程均已运行完当前周期的时间片，则使用课下实现的 RR 算法调度 RR 调度队列中的进程。需要注意的是，EDF 调度的进程可以在**任何时刻**抢占 RR 调度的进程，且 RR 调度的进程运行的时间片在被 EDF 抢占后**不发生变化**。例如，如果 RR 算法选择调度一个优先级为 5 的进程 A，并已经使其运行了 3 个时间片，此时 EDF 队列中产生了可以被调度的进程 B，则进程 B 会抢占进程 A 的运行，直至进程 B 运行完当前周期的时间片后，进程 A 继续运行剩余的 2 个时间片。
5. 此外，如果在某个周期内，使用 EDF 算法未能保证某进程运行完 `runtime` 个时间片，则剩余的时间片**不会**被保留至下一周期，而是直接作废。
### 参考实现思路
本题参考实现思路如下，你也可以采取其它思路，满足题目要求即可。
1. 在 `include/env.h` 中添加以下声明：
```
LIST_HEAD(Env_edf_sched_list, Env);  
extern struct Env_edf_sched_list env_edf_sched_list; // EDF 调度队列
struct Env *env_create_edf(const void *binary, size_t size, int runtime, int period);
```
注：由于 EDF 算法不需要在队尾插入或取出的操作，因此我们推荐使用 LIST 结构实现 EDF 调度队列。
2. 在 `kern/env.c` 中添加 `env_edf_sched_list` 的定义，**并在** `env_init` **函数中初始化** `env_edf_sched_list`。
`struct Env_edf_sched_list env_edf_sched_list; // EDF 调度队列`

3. 在 `include/env.h` 的 `Env` 结构体中添加以下字段：
```
LIST_ENTRY(Env) env_edf_sched_link; // 构造 env_edf_sched_list 的链表项 	
u_int env_edf_runtime; // EDF 调度参数：进程在每个周期内需要运行的时间片
u_int env_edf_period; // EDF 调度参数：进程的运行周期 	
u_int env_period_deadline; // 进程当前周期的截止时间 	
u_int env_runtime_left; // 进程当前周期剩余的时间片
```
4. 在 `kern/env.c` 中仿照 `env_create` 实现 `env_create_edf` 函数，其中需要初始化进程控制块的相关字段，参考如下：
```
struct Env *env_create_edf(const void *binary, size_t size, int runtime, int period) { 	
...  	
e->env_edf_runtime = runtime; 	
e->env_edf_period = period; 	
e->env_period_deadline = 0; // 初始化为 0，使进程在首次调用 schedule 函数时触发条件判断，进入首个运行周期 	
e->env_status = ENV_RUNNABLE;  
	... 
}
```
5. 修改 `kern/sched.c` 中的 `schedule` 函数，实现 EDF 调度算法。参考实现方式如下：
```
void schedule(int yield) {
 	static int clock = -1; // 当前时间片，从 0 开始计数
  	clock++;  	
  	/* (1) 遍历 env_edf_sched_list，如果进程进入了新的运行周期（可通过 clock == env_period_deadline 判断），则更新 env_period_deadline，并将 env_runtime_left 设置为 env_edf_runtime。 */ 	
  	/* 在此实现你的代码 */  	
  	/* (2) 遍历 env_edf_sched_list，选取 env_runtime_left 大于 0 且 env_period_deadline 最小的进程调度（若相同，则选择 env_id 最小的进程）。如果不存在这样的进程，则不进行调度。 */ 	
  	/* 在此实现你的代码 */  	
  	/* (3) 使用课下实现的 RR 算法调度 env_sched_list 中的进程。 */ 			
  	static int count = 0; // remaining time slices of current env 		
  	struct Env *e = curenv; // 请根据提示修改这行代码  	
  	/* 请将 Exercise 3.12 中的代码粘贴至此 */ 
}
```
### 提示
1. 你可以使用 `LIST_FOREACH` 宏遍历队列，示例如下：
```
struct Env *env; // 循环变量 
LIST_FOREACH (env, &env_edf_sched_list, env_edf_sched_link) { 	
// 在这里对 env 进行操作 
}
```
2. 在课下代码中，我们定义 `struct Env *e = curenv`，随后对 `e` 进行了一系列的判断和操作。在本题中，为了使 RR 算法的调度行为不受 EDF 抢占的影响，你可能需要适当修改这一设计，使 `e` 的初值为**上次使用 RR 算法调度的进程**，并在必要时新增全局变量或静态变量。你无需考虑进程退出的情况，详见“评测说明”。**如果你在测试样例时遇到** `address too low` **等访问空指针引发的异常，请检查是否正确实现了这一修改。**
---
`kern/env.c`
```c
struct Env *env_create_edf(const void *binary, size_t size, int runtime, int period) {
	struct Env *e;
	panic_on(env_alloc(&e, 0));
	e->env_edf_runtime = runtime;
	e->env_edf_period = period;
	e->env_period_deadline = 0; // 初始化为 0，使进程在首次调用 schedule 函数时触发条件判断，进入首个运行周期
	e->env_status = ENV_RUNNABLE;
	load_icode(e, binary, size);
	LIST_INSERT_HEAD(&env_edf_sched_list, e, env_edf_sched_link);
}
```
`kern/sched.c`
```c
void schedule(int yield) {
	static int clock = -1; // 当前时间片，从 0 开始计数
	clock++;
	/* (1) 遍历 env_edf_sched_list，如果进程进入了新的运行周期（可通过 clock == env_period_deadline 判断），则更新 env_period_deadline，并将 env_runtime_left 设置为 env_edf_runtime。 */
	/* 在此实现你的代码 */
	struct Env *env;
	LIST_FOREACH(env, &env_edf_sched_list, env_edf_sched_link){
		if(clock == env->env_period_deadline){
			env->env_period_deadline += env->env_edf_period;
			env->env_runtime_left = env->env_edf_runtime;
		}
	}
	/* (2) 遍历 env_edf_sched_list，选取 env_runtime_left 大于 0 且 env_period_deadline 最小的进程调度（若相同，则选择 env_id 最小的进程）。如果不存在这样的进程，则不进行调度。 */
	/* 在此实现你的代码 */
	struct Env *e1=NULL;
	int min = 2147483600;
	int envid=2147483600;
	LIST_FOREACH(env, &env_edf_sched_list, env_edf_sched_link){
		if(env->env_runtime_left<=0)continue;
		if(env->env_period_deadline < min){
			min=env->env_period_deadline;
			e1=env;
			envid=env->env_id;
		}
		else if(env->env_period_deadline == min && env->env_id<envid){
			e1=env;
			envid=env->env_id;
		}
	}
	if(e1!=NULL){
		e1->env_runtime_left--;
		env_run(e1);
	}
	/* (3) 使用课下实现的 RR 算法调度 env_sched_list 中的进程。 */
	static int count = 0; // remaining time slices of current env
	static struct Env *RR_env=NULL;
	struct Env *e = RR_env; // 请根据提示修改这行代码
	/* 请将 Exercise 3.12 中的代码粘贴至此 */
	if(yield || count == 0 || e == NULL || e->env_status != ENV_RUNNABLE){
		if(e!=NULL && e->env_status == ENV_RUNNABLE){
			TAILQ_REMOVE(&env_sched_list, e, env_sched_link);
			TAILQ_INSERT_TAIL(&env_sched_list, e, env_sched_link);
		}
		e = TAILQ_FIRST(&env_sched_list);
		if(e==NULL){
			panic("schedule: no runnable envs\n");
		}
		count = e->env_pri;
	}
	count--;
	RR_env=e;
	env_run(e);
}
```
善用 `static` 来保存一些变量

## Extra
且我们要实现自定义的异常处理——通过**修改相应的 lw 或 sw 指令**，将未 4 字节对齐的地址的低 2 位（二进制格式下）置 0 ，得到符合对齐要求的地址。例如：对于地址 `0x7f000009`，需要将其修改为 `0x7f000008`（即修改后地址 `new_addr = old_addr & ~0x3`），方可得到符合要求的地址。**注意，这里我们要求仅修改指令中的立即数部分，不要修改任何寄存器中的值**
### 提示
1. 可以在 `kern/genex.S` 中，用 `BUILD_HANDLER` 宏来构建异常处理函数：
    ```
    BUILD_HANDLER adel do_adel
    BUILD_HANDLER ades do_ades
    ```
2. 可以在 `kern/traps.c` 修改异常向量组，并实现异常处理函数：
    ```
    // 声明 handle 函数 
    extern void handle_adel(void); 
    extern void handle_ades(void);  
    // exception_handlers 请按以下代码实现 
    void (*exception_handlers[32])(void) = { 	
    	[0 ... 31] = handle_reserved, 	
    	[0] = handle_int, 	
    	[2 ... 3] = handle_tlb, 	
    	[4] = handle_adel, 	
    	[5] = handle_ades, 
    #if !defined(LAB) || LAB >= 4 	
    	[1] = handle_mod, 	
    	[8] = handle_sys, 
    #endif 
    };  
    void do_adel(struct Trapframe *tf) {  	
    	// 在此实现相应操作以使修改后指令符合要求 
    }  
    void do_ades(struct Trapframe *tf) {  	
    	// 在此实现相应操作以使修改后指令符合要求 
    }
    ```
---
```c
void do_adel(struct Trapframe *tf) { // 处理 lw
	u_long va = tf -> cp0_epc;
	Pte * pte;
	page_lookup(curenv -> env_pgdir, va, &pte);
	u_long pa = PTE_ADDR(*pte) | (va & 0xfff);
	u_long kva = KADDR(pa);
	u_int * instr = (u_int *) kva;
	u_int base = ((*instr) >> 21) & 0x1F;
	u_int rt = ((*instr) >> 16) & 0x1F;
	u_int imm = (*instr) & 0xffff;
	u_int immm = imm;
	if(imm & 0x8000) immm |= 0xFFFF0000;
	u_int loc = tf -> regs[base] + immm;
	u_int offset = loc & 0x3;
	u_int ans = imm - offset;
	u_int new_inst = ((*instr) & (~0xffff)) | ans;
	*instr = new_inst;
	printk("AdEL handled, new imm is : %04x\n", new_inst & 0xffff); // 这里的 new_inst 替换为修改后的指令
	tf -> regs[rt] = (*((u_int *)(loc & (~0x3))));
	tf->cp0_epc += 4;
}

void do_ades(struct Trapframe *tf) { // 处理 sw
 	u_long va = tf -> cp0_epc;
	Pte * pte;
	page_lookup(curenv -> env_pgdir, va, &pte);
	u_long pa = PTE_ADDR(*pte) | (va & 0xfff);
	u_long kva = KADDR(pa);
	u_int * instr = (u_int *) kva;
	u_int base = ((*instr) >> 21) & 0x1F;
	u_int rt = ((*instr) >> 16) & 0x1F;
	u_int imm = (*instr) & 0xffff;
	u_int immm = imm;
	if(imm & 0x8000) immm |= 0xFFFF0000;
	u_int loc = tf -> regs[base] + immm;
	u_int offset = loc & 0x3;
	u_int ans = imm - offset;
	u_int new_inst = ((*instr) & (~0xffff)) | ans;
	*instr = new_inst;
	printk("AdES handled, new imm is : %04x\n", new_inst & 0xffff); // 这里的 new_inst 替换为修改后的指令
	*((u_int *)(loc & (~0x3))) = tf -> regs[rt];
	tf->cp0_epc += 4;	// 在此实现相应操作以使修改后指令符合要求
}
```