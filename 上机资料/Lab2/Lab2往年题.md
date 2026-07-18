2023 年之前的代码结构不同，不具有参考价值
# 2023
## Exam
对于给定的页目录 pgdir，统计其包含的所有二级页表中满足以下条件的页表项：
1. 页表项有效；
2. 页表项映射的物理地址为给定的 Page `*pp` 对应的物理地址；
3. 页表项的权限包含给定的权限 `perm_mask`
实现 `page_perm_stat(Pde *pgdir, struct Page *pp, u_int perm_mask)`

---
```c
u_int page_perm_stat(Pde *pgdir, struct Page *pp, u_int perm_mask){
	int count=0;
	Pde* pde;
	Pte* pte;
	for(int i=0;i<1024;i++){
		pde=pgdir+i; //一级页表的每一项
		if(!(*pde & PTE_V)){  //当前页目录无效
			continue;
		}
		Pte* pte_basic=(Pte*)KADDR(PTE_ADDR(*pde));
		for(int j=0;j<1024;j++){
			pte=pte_basic+j;
			if(!(*pte & PTE_V)){
				continue;
			}
			if((page2pa(pp)==PTE_ADDR(*pte))&&((*pte) & perm_mask)==perm_mask){
				count++;
			}
		}
	}
	return count;
}
```
遍历所有二级页表：先遍历一级页表的每一项（一共 1024 项），找到一级页表所对应的二级物理页，然后遍历二级物理页中的每一项
从页表项中读出来的是 | 20 位物理地址 | 12 位 perm |，需要把后 12 位清除得到二级页表的物理地址/最终物理地址 `PTE_ADDR`，要利用这个地址找到二级页表的虚拟地址需要用 `VADDR` 转换
有页表指针 `Page *` 得到对应的物理地址 `page2pa`

给定的权限 `perm_mask` 不一定只有一位，`((*pte) & perm_mask)==perm_mask` 是标准的多权限检测方法
```c
//已知Pde *pgdir
Pde *pde = pgdir + i; 
   /* pde:                   第i个页目录项对应的虚拟地址
      (*pde):                第i个页目录项内容
      PTE_ADDR(*pde):        第i个页目录项内容中的物理地址 = 第i个页表的物理基地址 
      KADDR(PTE_ADDR(*pde)): 第i个页表的虚拟基地址*/
Pte *pte = (Pte*)KADDR(PTE_ADDR(*pde)) + j; 
   /* pte:            第j个页表项对应的虚拟地址
      (*pde):         第j个页表项内容 */
u_long va =  (i << 22) | (j << 12) | offset ; // va 虚拟地址
u_long i  = PDX(va);
u_long j  = PTX(va);
```
## Extra
在一个支持两级页表的操作系统中，实现基于页表的虚拟内存交换机制（swap mechanism），包括以下两个功能：
1. Passive Swap Out  `swap_alloc`
当系统没有可用的空闲物理页时，需要将某些物理页换出到磁盘交换区，并更新所有映射该物理页的页表项。
要求：
- 在页表中查找所有映射到目标物理页的页表项
- 将这些页表项修改为 swap 状态（设置 `PTE_SWP`，清除 `PTE_V`）
- 将物理页内容写入磁盘 swap 区
- 维护 TLB 一致性（调用 `tlb_invalidate`）
- 将释放的物理页加入可交换空闲链表
2. Active Swap In（`swap` /  `is_swapped`）
当进程访问一个已被换出的页面时，需要将其从磁盘恢复到内存：
- 通过页表项判断该虚拟页是否处于 swap 状态
- 若发生访问，分配新的物理页
- 从磁盘读取数据恢复到内存
- 更新所有相关页表项，使其重新指向物理内存页
- 清除 swap 标志，恢复 valid 标志
- 刷新 TLB
- 释放磁盘 swap 空间
```c
struct Page_list page_free_swapable_list;
static u_char *disk_alloc();
static void disk_free(u_char *pdisk);
void swap_init() {
	LIST_INIT(&page_free_swapable_list);
	for (int i = SWAP_PAGE_BASE; i < SWAP_PAGE_END; i += BY2PG) {
		struct Page *pp = pa2page(i);
		LIST_REMOVE(pp, pp_link);
		LIST_INSERT_HEAD(&page_free_swapable_list, pp, pp_link);
	}
}

void swap_walk(Pde * pgdir, u_long pa, u_long da, u_int asid, int type) {  //这个辅助函数可以代替下面的代码
	u_long dst = -1;
	if(type == 0) {
		dst = PTE_ADDR(pa);
	}else {
		dst = PTE_ADDR(da);
	Pte * pt_now_start = NULL;

	for(int i = 0; i < 1024; i++) {
		if((pgdir[i] & PTE_V) == 0) {
			continue;
		}
		pt_now_start = (Pte *)KADDR(PTE_ADDR(pgdir[i]));
		for(int j = 0; j < 1024; j++) {
			
			if(PTE_ADDR(pt_now_start[j]) != dst) {
				continue;
			}
			if((pt_now_start[j] & PTE_V) == 0) {
				continue;
			}
			if(type == 0) { //换出物理地址为pa的页，将所有指向pa的页表项修改
				pt_now_start[j] &= ~PTE_V;
				pt_now_start[j] |= PTE_SWP;
				pt_now_start[j] = PTE_ADDR(da) | (pt_now_start[j] & 0xFFF);
			} else { //换入
				pt_now_start[j] &= ~PTE_SWP;
				pt_now_start[j] |= PTE_V;
				pt_now_start[j] = PTE_ADDR(pa) | (pt_now_start[j] & 0xFFF);
			}
			tlb_invalidate(asid, (i << 22) | (j << 12));
		}
	}
	return;
}

// Interface for 'Passive Swap Out'
struct Page *swap_alloc(Pde *pgdir, u_int asid) {
	// Step 1: Ensure free page
	if (LIST_EMPTY(&page_free_swapable_list)) {
		/* Your Code Here (1/3) */
		u_char  *disk_swap = disk_alloc();
		u_long da = (u_long)disk_swap;
		struct Page *p = pa2page(SWAP_PAGE_BASE);//这里策略是只换0x3900000处的页
		for (u_long i = 0; i < 1024; i++) { //改变所有页表中映射到0x3900000的页表项
			Pde *pde = pgdir + i;
			if ((*pde) & PTE_V) {
				for (u_long j = 0; j < 1024; j++) {
					Pte *pte = (Pte*)KADDR(PTE_ADDR(*pde)) + j;
					if (((*pte) & PTE_V) && (PTE_ADDR(*pte) == SWAP_PAGE_BASE) ) {
						(*pte) = ((da / BY2PG) << 12) | ((*pte) & 0xfff);
						//上式作用等价于(*pte) = PTE_ADDR(da) | ((*pte) & 0xfff);保留后面的所有12位offset
						(*pte) = ((*pte) | PTE_SWP)  & (~PTE_V);
						tlb_invalidate(asid, (i << 22) | (j << 12) ); //tlb_invalidate(asid, va);
					}
				}
			}
		}
		memcpy((void *)da, (void *)page2kva(p), BY2PG); 
		//这里没有再删掉页控制块p对应的内容，是因为跳出该if之后，会执行剩下的语句，其中倒数第2句会帮助情空
		LIST_INSERT_HEAD(&page_free_swapable_list, p, pp_link);
	}

	// Step 2: Get a free page and clear it
	struct Page *pp = LIST_FIRST(&page_free_swapable_list);
	LIST_REMOVE(pp, pp_link);
	memset((void *)page2kva(pp), 0, BY2PG);

	return pp;
}

// Interfaces for 'Active Swap In'
static int is_swapped(Pde *pgdir, u_long va) {
	/* Your Code Here (2/3) */
	Pde *pde = pgdir + PDX(va);
	if (*pde & PTE_V) {
		Pte *pte = (Pte*)KADDR(PTE_ADDR(*pde)) + PTX(va);
		if ((*pte & PTE_SWP) && !(*pte & PTE_V)) {
			return 1;
		}
	}
	return 0;
}

static void swap(Pde *pgdir, u_int asid, u_long va) {
	/* Your Code Here (3/3) */
	struct Page *pp = swap_alloc(pgdir, asid); //可用于交换的内存块的页控制块
	u_long da = PTE_ADDR(*((Pte*)KADDR(PTE_ADDR(*(pgdir + PDX(va)))) + PTX(va))); //找到最终物理地址（页对齐）
	memcpy((void *)page2kva(pp), (void *)da, BY2PG);

	for (u_long i = 0; i < 1024; i++) { //所有页表项记录的映射在外存的页表项改到新申请下来的swap的内存地址
		Pde *pde = pgdir + i;
		if (*pde & PTE_V) {
			for (u_long j = 0; j < 1024; j++) {
				Pte *pte = (Pte*)KADDR(PTE_ADDR(*pde)) + j;
				if (!(*pte & PTE_V) && (*pte & PTE_SWP) && (PTE_ADDR(*pte) == da)) {
					//以下三句话含义均可类比于 swap_alloc
					(*pte) = ((page2pa(pp) / BY2PG) << 12) | ((*pte) & 0xfff);
					(*pte) = ((*pte) & ~PTE_SWP) | PTE_V;
					tlb_invalidate(asid, (i << 22) | (j << 12) );
				}
			}
		}
	}
	disk_free((u_char *)da);
	return;
}
Pte swap_lookup(Pde *pgdir, u_int asid, u_long va) {
	// Step 1: If corresponding page is swapped out, swap it in
	if (is_swapped(pgdir, va)) {
		swap(pgdir, asid, va);
	}

	// Step 2: Look up page table element.
	Pte *ppte;
	page_lookup(pgdir, va, &ppte);

	// Step 3: Return
	return ppte == NULL ? 0 : *ppte;
}

// Disk Simulation (Do not modify)
u_char swap_disk[SWAP_DISK_NPAGE * BY2PG] __attribute__((aligned(BY2PG)));
u_char swap_disk_used[SWAP_DISK_NPAGE];

static u_char *disk_alloc() {
	int alloc = 0;
	for (;alloc < SWAP_DISK_NPAGE && swap_disk_used[alloc]; alloc++) {
		;
	}
	assert(alloc < SWAP_DISK_NPAGE);
	swap_disk_used[alloc] = 1;
	return &swap_disk[alloc * BY2PG];
}

static void disk_free(u_char *pdisk) {
	int offset = pdisk - swap_disk;
	assert(offset % BY2PG == 0);
	swap_disk_used[offset / BY2PG] = 0;

}
```
置 0 要用 `& ~`，置 1 要用 `|`
找到最终物理地址（页对齐的）`u_long da = PTE_ADDR(*((Pte*)KADDR(PTE_ADDR(*(pgdir + PDX(va)))) + PTX(va)));`

---
## 跳转
在命令行根目录执行 `ctags -R *`
在 vim 中跳转：打开要查看的代码文件，将光标移动到函数名或结构体上，按下 `CTRL+]`，可以跳转到函数或结构体的定义处，再按下 `CTRL+o` 跳转回之前位置
## 查找
`grep -r ` 命令行查找
在 vim 中查找：按 `/` 输入搜索样式，按 `Enter` 搜索，按 `n` 搜索下一个匹配项，`N` 查找前一个匹配项

## `Debugk.h` 法
新建 `include/debugk.h` :
```c
#ifndef _DBGK_H_
#define _DBGK_H_
#include <printk.h>
#define DEBUGK // 可注释

#ifdef DEBUGK
#define DEBUGK (fmt, ...) do { printk ("debugk:: " fmt, ##__VA_ARGS___);} while (0)
#else
#define DEBUGK (...)
#endif
#endif // !_DBGK_H_
```
要想 debug 哪个 .c 文件就在文件前面加上 `#include <debugk.h>`
在 assert 处想要输出的地方加上：
`DEBUGK ("ckpt%d-待填入语句\n", 数字表示是加的第几个 DEBUGK);`
运行对应的 make && make run，查看运行结果，如果卡在了哪里就能由 `debugk:: ckpy` 看出来
如果不行 debug 的内容输出影响对于整体程序的输出，可以注释掉 ` include/debugk.h` 的下面这一行：
`/* #define DEBUGK // 可注释 */`

# 2024
## Exam
写程序 `page_filter` 检测虚拟地址在 `lower_limit` 到 `upper_limit` 左闭右开中对应的物理页被引用次数大于 num 的页的数量
辅助函数：
`page_filter_pte` 查找给定一级页表地址，查询该一级页表地址对应的二级页的第 `[lt, rt)` 页中被引用次数大于 num 的页的数量。
```c
u_int page_filter_pte(Pde *pgdir, u_long pdx, u_int lt, u_int rt, u_int num) { //给定一级页表地址，查询该一级页表地址对应的二级页的第 `[lt, rt)` 页中被引用次数大于 num 的页的数量
	u_int ans = 0;
	if (!(pgdir[pdx] & PTE_V)) return 0;
	Pte *pgt = (Pte *)KADDR(PTE_ADDR(pgdir[pdx]));
	for (u_int i = lt; i < rt; i++) {
		Pte cur_pgt = pgt[i];
		if (!(cur_pgt & PTE_V)) continue;
		struct Page *pp = pa2page(cur_pgt);
		if (pp->pp_ref >= num) ans++;
	}
	return ans;
}

u_int page_filter(Pde *pgdir, u_int va_lower_limit, u_int va_upper_limit, u_int num) {
	if (va_lower_limit >= va_upper_limit) return 0;
	u_int left = PDX(va_lower_limit), right = PDX(va_upper_limit),
	      lt = PTX(va_lower_limit), rt = PTX(va_upper_limit);
	if (left == right) {
		return page_filter_pte(pgdir, left, lt, rt, num);
	}
	else {
		u_int ans = page_filter_pte(pgdir, left, lt, 1024, num);
		for (int i = left + 1; i < right; i++) {
			ans += page_filter_pte(pgdir, i, 0, 1024, num);
		}
		ans += page_filter_pte(pgdir, right, 0, rt, num);
		return ans;
	}	
}
```
---
```c
u_int page_filter(Pde *pgdir, u_int va_lower_limit, u_int va_upper_limit, u_int num){
	u_int count=0;
	Pte *pte; //这里的pte是pte_base,该页的基地址
	if(va_lower_limit >= va_upper_limit)return 0;
	if(PDX(va_lower_limit)==PDX(va_upper_limit)){
		pte=VADDR(PTE_ADDR(pgdir+PDX(va_lower_limit)));
		if(*(pgdir+PDX(va_lower_limit))&PTE_V){
			for(u_long j=PTX(va_lower_limit) ; j<PTX(va_upper_limit) ; j++){
				if((*(pte+j) & PTE_V)){
					struct Page *pp=pa2page(PTE_ADDR(*(pte+j)));
					if(pp->pp_ref>=num)count++;
				}
			}
		}
		return count;
	}
	for(u_long i=PDX(va_lower_limit); i<=PDX(va_upper_limit); i++){
		if(PDX(va_lower_limit)==i){
			pte=VADDR(PTE_ADDR(pgdir+PDX(va_lower_limit)));
			if(!(*(pgdir+PDX(va_lower_limit))&PTE_V))continue;
			for(u_long j=PTX(va_lower_limit);j<1024;j++){
				if((*(pte+j) & PTE_V)){
					struct Page *pp=pa2page(PTE_ADDR(*(pte+j)));
					if(pp->pp_ref>=num)count++;
				}
			}
		}
		else if(PDX(va_upper_limit)==i){
			pte=VADDR(PTE_ADDR(pgdir+PDX(va_lower_limit)));
			if(!(*(pgdir+PDX(va_lower_limit))&PTE_V))continue;
			for(u_long j=0;j<PTX(va_upper_limit);j++){
				if((*(pte+j) & PTE_V)){
					struct Page *pp=pa2page(PTE_ADDR(*(pte+j)));
					if(pp->pp_ref>=num)count++;
				}
			}
		}
		else{
			pte=VADDR(PTE_ADDR(pgdir+PDX(va_lower_limit)));
			if(!(*(pgdir+PDX(va_lower_limit))&PTE_V))continue;
			for(u_long j=0;j<1024;j++){
				if((*(pte+j) & PTE_V)){
					struct Page *pp=pa2page(PTE_ADDR(*(pte+j)));
					if(pp->pp_ref>=num)count++;
				}
			}
		}
	}
	return count;
}
```
## Extra（没有完整代码，纯靠猜测）
实现一个 **Buddy System（伙伴系统）** 的基本机制：
- 内存块大小是 **2^k**（仅支持 4096 B 和 8192 B）
- 当需要小块内存但只有大块时 → **split**
- 释放时如果 buddy 空闲 → **merge**
- `buddy_free_list[0]` 存储单独一页，`buddy_free_list[1]` 存储一对页
`buddy_alloc`：分配满足 `size` 的页块，返回分配的页数或没有空闲块返回 `-E_NO_MEM`
分配规则：当 size 小于等于一页，优先分配 `buddy_free_list[0]`，如果没有则拆分一个两页；如果大于一页，则分配一对
拆分操作：把一对页面的第一页分配出去，第二页归到 `buddy_free_list[0]` 中
`void buddy_free(struct Page *pp, int npp)` 给定要释放的页和页数
如果释放的是两页则直接插入 `buddy_free_list[1]`，如果释放的是一页则检测是否可合并，不在则直接插入 `buddy_free_list[0]`
合并操作：如果伙伴在 `buddy_free_list[0]` 中，则将其取出，合并到 `buddy_free_list[1]` 中
```c
#include <buddy.h>

struct Page_list buddy_free_list[2];
struct Page* buddies[1024];
u_long cnt = 0;
void buddy_init() {
	LIST_INIT(&buddy_free_list[0]);
	LIST_INIT(&buddy_free_list[1]);
	for (int i = BUDDY_PAGE_BASE; i < BUDDY_PAGE_END; i += PAGE_SIZE) {
		struct Page *pp = pa2page(i);
		LIST_REMOVE(pp, pp_link);
	}
	for (int i = BUDDY_PAGE_BASE; i < BUDDY_PAGE_END; i += 2 * PAGE_SIZE) {
		struct Page *pp = pa2page(i);
		LIST_INSERT_HEAD(&buddy_free_list[1], pp, pp_link);
	}
}

int buddy_alloc(u_int size, struct Page **new){
	if(size<=PAGE_SIZE){
		if(!LIST_EMPTY(&buddy_free_list[0])){
			*new = LIST_FIRST(&buddy_free_list[0]);
			LIST_REMOVE(*new, pp_link);
			return 1;
		}else{
			if(LIST_EMPTY(&buddy_free_list[1]))return -E_NO_MEM;
			*new = LIST_FIRST(&buddy_free_list[1]);
			LIST_REMOVE(*new,pp_link);
			struct Page * buddy = pa2page(page2pa(new)+PAGE_SIZE);
			LIST_INSERT_HEAD(&buddy_free_list[0],buddy,pp_link);
			return 1;
		}
	}
	else{
		if(!LIST_EMPTY(&buddy_free_list[1])){
			*new = LIST_FIRST(&buddy_free_list[1]);
			LIST_REMOVE(*new, pp_link);
			return 2;
		}
		return -E_NO_MEM;
	}
}

void buddy_free(struct Page *pp, int npp){
	if(npp==2){
		LIST_INSERT_HEAD(&buddy_free_list[1], pp, pp_link);
		return;
	}
	u_long pa = page2pa(pp);
	u_long buddypa = pa ^ PAGE_SIZE;
	struct Page* buddy = pa2page(buddypa);
	struct Page* i;
	LIST_FOREACH(i, &buddy_free_list[0], pp_link){
		if(i == buddy){
			LIST_REMOVE(p,pp_link);
			struct Page *merged;
			if(page2pa(pp)<page2pa(i)){
				merged = pp;
			}else{
				merged = i;
			}
			LIST_INSERT_HEAD(&buddy_free_list[1],merged,pp_link);
			return;
		}
	}
	LIST_INSERT_HEAD(&buddy_free_list[0],pp,pp_link);
}
```
如何用物理地址计算页的 buddy `buddy = pa ^ PAGE_SIZE`
等价于 `low page  -> buddy = pa + PAGE_SIZE，high page -> buddy = pa - PAGE_SIZE`
# 2025
## Exam
**遍历页表查找符合权限要求的页**
在操作系统运行过程中，我们常需要取消地址映射。比如进程终止时清空整个地址空间的映射，或者进行物理页框的换出（`swap`），抑或是更改某段虚拟内存的保护级别。在本题中，你需要实现一个函数 `page_conditional_remove`，取消满足一定条件的页表项到对应的物理页框的映射。
`u_int page_conditional_remove(Pde *pgdir, u_int asid, u_int perm_mask, u_long begin_va, u_long end_va);`
该函数各参数的意义，函数的具体功能描述如下：
通过调用此函数，取消页目录 `pgdir` 对应的 所有有效二级页表项（下称 页表项 ） 中，满足下面两个条件的页表项与对应的物理页框之间的映射。
- 虚拟地址范围在 **`[begin_va, end_va)`** 之间（注意区间开闭），测试样例保证 `begin_va` 和 `end_va` 被 `PAGE_SIZE` 整除；
- 权限位和 `perm_mask` 指定的权限位交集非空。
最后返回取消映射的页表项个数。
参数 `asid` 用于 `tlb` 一致性的维护。
提示：可以仿照 `page_remove` 实现这个函数，具体来说：
1. 可以使用 `page_lookup` 函数实现页表项的查找
2. 可以使用 `page_decref` 函数实现映射的取消
3. 记得使用 `tlb_invalidate` 无效化 tlb

---
```c
u_int page_conditional_remove(Pde *pgdir, u_int asid, u_int perm_mask, u_long begin_va, u_long end_va){
	Pte *pte;
	u_long tmp=begin_va;
	u_int sum=0;
	while(tmp<end_va){
		struct Page *pp = page_lookup(pgdir, tmp, &pte);
		if(pp == NULL){
			tmp+=PAGE_SIZE;
			continue;
		}
		if(!(*pte & perm_mask)){
			tmp+=PAGE_SIZE;
			continue;
		}
		page_decref(pp);
		*pte=0;
		tlb_invalidate(asid, tmp);
		sum++;
		tmp+=PAGE_SIZE;
	}
	return sum;
}
```
## Extra
**内存管理——申请 + 释放**

管理一个用户空间的堆区域，使用的是可变分区
对于每个分区，有一个元数据，占用 24 B，内容就是一个结构体，包含这个块的信息以及验证信息
- 对于 `malloc()` 就是要从给定的链表中通过首次适应算法找到一个满足条件的空闲块，然后按要求分给它
	- 计算需要分配的 8 字节对齐的字节数
	- 从 0 x 80400000 处开始，遍历链表，直到找到剩余空间大于等于 size 的元数据
	- 当需要分配的 size 小于等于剩余空间大小时：若剩余空间大小，除去分配给用户的内存空间 size，剩余大小不足分配一个新的的元数据与至少 8 字节的空闲空间，则剩余空间一齐分配给调用者；若剩余空间大小，除去分配给用户的内存空间 size，仍剩余一个元数据的空间与对应至少 8 字节的空闲空间可以使用，则在分配的数据空间 size 后，再建立新的元数据，并维护元数据。
- 对于 `free()` 是给定一个地址，判断该位置是否可以释放，可以释放的话就从链表的前后两项中看是否可以合并
	- 判断当前地址 p 是否在合理的范围内 ` [HEAP_BEGIN + MBLOCK_SIZE, HEAP_BEGIN + HEAP_SIZE]`
	- 通过当前地址 p 减去 MBLOCK_SIZE 得到 MBlock 应在位置
	- 判断当前 MBlock 是否合法，可以通过元数据中指向首地址的指针 ptr == data 判断（保证测试中可以使用）
	- 当需要释放空闲区间，且相邻存在空闲区间时：若后一个区间空闲，将后元数据清除，空间大小加到当前区间元数据中，修改指针位置，设为空闲；若前一个区间空闲，将当前元数据清除，空间大小加到前区间元数据中，修改指针位置。
```c
//malloc.h
#ifndef _MALLOC_H_
#define _MALLOC_H_

#include <pmap.h>

#define HEAP_BEGIN 0x80400000
#define HEAP_SIZE 0x400000

#define MBLOCK_SIZE sizeof(struct MBlock)

#define MBLOCK_PREV(elm, field) (struct MBlock *)((elm)->field.le_prev) // place entry at first

LIST_HEAD(MBlock_list, MBlock);
typedef LIST_ENTRY(MBlock) MBlock_LIST_entry_t;

struct MBlock {
	MBlock_LIST_entry_t mb_link;

	u_int size;    // size of the available space, if allocated, is the size of allocated space
	void *ptr;     // pointer to the begin of block, as a magic number to check for validity
	u_int free;    // 1 if block is free, 0 if the block is allocated
	u_int padding; // padding to make size of block multiple of 8
	char data[];   // data of the block, allocated for user
};

void malloc_init(void);
void *malloc(size_t size);
void free(void *p);

#endif
```
---
```c
#include <malloc.h>

struct MBlock_list mblock_list;

void malloc_init() {

	printk("malloc_init begin\n");

	LIST_INIT(&mblock_list);

	struct MBlock *heap_begin = (struct MBlock*) HEAP_BEGIN;

	printk("heap_begin: 0x%X\n", heap_begin);

	heap_begin->size = HEAP_SIZE - MBLOCK_SIZE;
	heap_begin->ptr = (void*) heap_begin->data;
	heap_begin->free = 1;

	LIST_INSERT_HEAD(&mblock_list, heap_begin, mb_link);

	printk("malloc_init end\n");

}

void *malloc(size_t size) {
	/* Your Code Here (1/2) */
	size = ROUND(size, 8);
	struct MBlock * block;
	LIST_FOREACH(block, &mblock_list, mb_link) {
		//
		//printk("%d %d\n", block -> size, MBLOCK_SIZE);
		//
		if((block -> size) >= size && (block -> free)) {
			size_t remain = (block -> size) - size;
			if(remain < MBLOCK_SIZE + 8) {
				size += MBLOCK_SIZE + 8;
				block -> free = 0;
				
				return (void *)(block -> data);
			} else {
				block -> free = 0;
				
				struct MBlock * now = (struct MBlock *)((block -> data) + (size));
				now -> size = (block -> size) - MBLOCK_SIZE - size;
				now -> ptr = (void *)(now -> data);
				now -> free = 1;
				// printk("now: %d\n", now -> size);
				LIST_INSERT_AFTER(block, now, mb_link);

				block -> size = size;
				// printk("%d %d\n", block -> size, now -> size);
				return (void *)(block -> data);
			}
		}
	}
	return NULL;
}

void free(void *p) {
	/* Your Code Here (2/2) */
	if((u_int)p > HEAP_BEGIN + HEAP_SIZE || (u_int)p < HEAP_BEGIN + MBLOCK_SIZE) return;
	struct MBlock * block = (struct MBlock *)(p - MBLOCK_SIZE);
	if(!(block -> ptr == block -> data)) return;
	block->free=1;
	struct MBlock *lastp = MBLOCK_PREV(block,mb_link);
	struct MBlock *nextp = LIST_NEXT(block, mb_link);
	if(nextp!=NULL && nextp->free==1){
		block->size+=nextp->size+24; //后面块的MBlock也不需要了
		LIST_REMOVE(nextp,mb_link);
	}
	if(lastp!=NULL && lastp->free==1){
		lastp->size+=block->size+24;
		LIST_REMOVE(block,mp_link);
	}
}
```