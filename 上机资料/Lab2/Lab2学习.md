`Ctags`：在文件根目录中运行 `ctags -R .`，用 `ctrl+]` 跳转到定义

# Overall
- MOS 中的 `PADDR` 与 `KADDR` 这两个宏可以对位于 kseg 0 的虚拟地址和对应的物理地址进行转换。对于位于 **kuseg 的虚拟地址**，**MOS**中采用**两级页表**结构进行地址转换，即 kuseg 才需要用到页表
- 对页表进行操作时，硬件处于**内核态**，即页表的映射也是**线性映射**
## 物理内存管理流程
```
------- 4GB 的实际物理空间为 64MB
|kseg2|
-------
|kseg1|
-------
|kseg0|
|     |
|     | 页目录 + 页表
|     | 都申请且映射在此
|     |
~~~~~~~0x80430000
|pages| 页控制块
~~~~~~~0x80400000
|.text|
|.data| 存有 page_free_list，cur_pgdir
|.bss |
-------0x80000000
|     |
| ... |
|kuseg|
| ... |
|     |
-------

PS：页控制块 pages 指向所有的64MB中的所有 Page 
PS：page_free_list 为链表结构体类型，以双向链表空闲页管理块
PS：cur_pgdir 在tests测试中出现，从空闲页链表中申请一个地址块存放，即 cur_pgdir 指向页目录基址的虚拟地址
```
- `mips_detect_memory(u_int _memsize)`（`kern/pmap.c`）探测硬件的可用内存，其内存值已经由 `bootloader` 的 `ram_low_size` 返回，直接使用
    进行初始化 `memsize`：总物理内存对应的字节数
    得到 `npage`：总物理页数  
    
- `mips_vm_init()` （`kern/pmap.c`）调用 `alloc()` 函数初始化内存管理数据结构的空间分配（建立页式内存管理机制之前使用，建立数据结构管理内存）
    `void *alloc(u_int n, u_int align, int clear)`：分配 `n` 字节的空间并返回初始的虚拟地址，同时将地址按 `align` 字节对齐，若 `clear` 参数为真，则将申请的内存值清零
    
- `page_init()`（`kern/pmap.c`）初始化空闲页面链表 `page_free_list`，存储”没有被使用“的页控制块，进行页对齐，然后将已使用的空间对应的所有物理页面的也控制块的引用次数 `pp_ref` 标为 `1`，没有使用的标为 `0`
    
- `page_alloc(struct Page **new)`（`kern/pmap.c`）用于在 MOS 中申请存储空间，有空闲页面时取出链表头部的一页，将该页对应的页控制块的地址放到调用者指定的地方
    
- `page_decref(struct Page *pp)`（`kern/pmap.c`）将 `pp` 对应页控制块的引用次数减 1，如果引用次数变为 0，则调用 `page_free()` 将对应物理页面重新设置为空闲页面
    `page_free(struct Page * pp)` 将 `pp` 指向的也控制块重新插入到 `page_free_list` 中
## 虚拟内存管理
> 当 `page_lookup()` 函数在页表中找不到对应表项时，调用 `passive_alloc()`（`kern/tlbex.c`）函数进行处理，若该虚拟地址合法，会为此虚拟地址申请一个物理页面（`page_alloc()`），并将虚拟地址映射到该物理页面（`page_insert`），即进行被动页面分配
- `pgdir_walk(Pde *pgdir, u_long va, int create, Pte **ppte)`（`kern/pmap.c`）将一级页表基地址 `pgdir` 对应的两级页表结构中 `va` 虚拟地址所在的二级页表的指针存储在 `ppte` 指向的空间上（得到的二级页表的物理地址转化为在 `kseg0` 中的虚拟地址）**（顺带会创建二级页表）**
- `page_insert(Pde *pgdir, u_int asid, struct Page *pp, u_long va, u_int perm)`（`kern/pmap.c`）将一级页表基地址 `pgdir` 对应的两级页表结构中虚拟地址 `va` 映射到页控制块 `pp` 对应的物理页面，并将页表项权限设为 `perm`**（会将当前虚拟地址与申请到的真正对应的物理地址建立联系）**【guidebook P77】
- `struct Page *page_lookup(Pde *pgdir, u_long va, Pte **ppte)`（`kern/pmap.c`）返回一级页表基地址 `pgdir` 对应的两级页表结构中虚拟地址 `va` 映射的物理页面的页控制块，同时将 `ppte` 指向的空间设为对应的二级页表项地址
- `void page_remove(Pde *pgdir, u_int asid, u_long va)`（`kern/pmap.c`）删除一级页表基地址 `pgdir` 对应的两级页表结构中虚拟地址 `va` 对物理地址的映射
## 链表宏
```c
#define LIST_INIT(head)         \                                     
	do {                        \                                             LIST_FIRST((head)) = NULL;      \                             
	} while (0)
```
宏需要都写在同一行，可以是用 `\` 进行不同行的组织
加 `do{...}while(0)` 主要是为了安全性，保证是一个单一语句运行，防止遇到一些含花括号的语句出问题
```c
struct Page_list{
	struct Page {
		struct List_entry{
			struct Page *le_next;
			struct Page **le_prev;
		} pp_link;
		u_short pp_ref; // 页面引用次数
	}* lh_first; // 指向链表第一个页
}
```
`le_prev` 是一个指针的指针，它的作用是当删除一个元素时，更改前一个元素链表项的 `le_next`。也就是说 `le_prev` 指向的是该节点上一个节点的 `le_next` 指针的地址，也就是说可以直接在不知道上一个节点是什么的情况下就可以修改上一个节点的 `le_next` 指针，省去了删除操作时需要从头遍历找到上一个节点，保证删除时的效率和统一化。但是这个数据结构也不能直接知道其上一个节点到底是什么
## 页表及页表项规范
- 页表及页表项规范：
	- 每个页表占用空间为 `4KB` ，为一个物理页面大小，故其类型均为 `u_long`，被重命名为 `Pde & Pte`
	- 虚拟地址分配为 10 + 10 + 12
	- 每个页表项 32 位 = 20 位物理页号 + 12 位标志位
	- 标志位 = 高 6 位硬件标志 + 低 6 位软件标志
	- 低 6 位不会存入 TLB，高 6 位硬件标志位用户存入 `EntryLo` 寄存器，填入 TLB 时，仅将高 20 位的物理页号和高 6 位的硬件标志存入
- 注意：使用 `tlb_invalidate` 函数可以实现删除特定虚拟地址的映射，每当页表被修改，就需要调用该函数以保证下次访问相应虚拟地址时一定触发 TLB 重填，进而保证访存的正确性

Exercise 2.4
为什么要用 `page2kva` 把内核地址转换为虚拟地址，因为用到了函数 memset，操作系统看到的只能是虚拟地址

PADDR 和 KADDR 是对 kseg 0 的虚拟地址和物理地址进行转换的
PDX (va) 是获取虚拟地址 va 的 31-22 位（一级页表项的偏移量），PTX (va) 是获取虚拟地址 va 的 21-12 位（二级页表项的偏移量）

TLB
Key 的结构
[31-13]：VPN 2，是 VPN 的高 19位，用于匹配虚拟页号，由于一对映射共享一个键，所以不包含 $VA_{12}$
[12-8]：填补位和预留位，用于对齐，固定为 0
[7-0]：ASID，地址空间标识符，用于区分不同进程。

`_do_tlb_refill`
```c
while(page_lookup(cur_pgdir, va, &ppte) == NULL) {
	passive_alloc(va, cur_pgdir, asid);
}
```
为什么要用循环：`passive_alloc` 虽然尝试分配一个页面，但它并不保证 100% 成功（可能会存在资源竞争），或者在分配过程中可能发生状态切换，用循环保证一定可以分配到
```c
ppte = (Pte *)((u_long)ppte & ~0x7);
pentrylo[0] = ppte[0] >> 6;
pentrylo[1] = ppte[1] >> 6;
```
`page_lookup` 找回来的 `ppte` 是指向具体某一个页表项（PTE）的指针。
但在 MIPS 4 Kc 中，一个 TLB 项对应**一对**物理页（偶数页和奇数页）。
**`& ~0x7` 的作用**：将指针向下对齐到 8 字节边界（因为两个 4 字节的 PTE 组成一个 8 字节的对）。
这样，`ppte[0]` 永远指向那对页中的**偶数页**，`ppte[1]` 永远指向**奇数页**。

---
##  `pmap.h`
- **`struct Page *`**: 内核对物理页面的**管理对象**。是一个巨大的数组，用第 i 个元素代表物理内存中的第 i 个页框
- **`Physical Address (pa)`**: 硬件层面的**真实物理地址**。
- **`Virtual Address (va/kva)`**: 软件层面的**逻辑地址**。
- `static u_long freemem` 小于它的空间都已分配出去
### 1 . 结构体视图与物理视图的转换
`page2ppn` (Page to Physical Page Number)
- **功能**：计算某个 `Page` 结构体对应的是第几个物理页。
- **原理**：利用 **指针算术**。`pp - pages` 得到的是当前指针 `pp` 距离数组首地址 `pages` 的偏移量（即下标）。
`page2pa` (Page to Physical Address)
- **功能**：将 `Page` 结构体转换为真实的物理地址。
- **原理**：先调用 `page2ppn` 拿到页码，然后左移 `PGSHIFT`（12 位），相当于乘以 4096。**公式：** $PA = Index \times 4096$
`pa2page` (Physical Address to Page)
- **功能**：给定一个物理地址，找到管理它的那个 `Page` 结构体。
- **原理**：先用 `PPN(pa)` 拿到地址对应的页码（右移 12 位），然后去 `pages` 数组里通过下标索引取地址 `&pages[index]`。
### 2. 虚拟地址与物理视图的转换
 `page2kva` (Page to Kernel Virtual Address)
- **功能**：将管理对象 `Page` 转换成内核可以直接访问的虚拟地址。
- **原理**：`Page` -> `pa` (物理地址) -> `KADDR` (内核虚拟地址)。
- **注**：内核通常会将整个物理内存线性映射到高位虚拟地址，`KADDR` 只是做简单的加法偏移（`+0x8000 0000`）。
### 3. CPU 硬件页表查找(`va2pa`)
```c
static inline u_long va2pa(Pde *pgdir, u_long va) { //pgdir页目录基址，va待查找的虚拟地址
        Pte *p;

        pgdir = &pgdir[PDX(va)]; //PDX获取虚拟地址高六位，找到对应页目录项
        if (!(*pgdir & PTE_V)) { //有效性检查，判断V标志位是否有映射
                return ~0;
        }
        p = (Pte *)KADDR(PTE_ADDR(*pgdir));
        if (!(p[PTX(va)] & PTE_V)) {
                return ~0;
        }
        return PTE_ADDR(p[PTX(va)]);
}
```
---
##  `queue.h`
### 结构体定义
```c
struct Page{
	struct{
		struct Page *le_next;
		struct Page **le_prev;
	}pp_link;
	u_short pp_ref;
};
struct Page_list{
	struct Page* lh_first;
};
```
### 宏
- `LIST_HEAD(name,type)` 定义头结构体` Page_list`
- `LIST_ENTRY(type)` 用来定义 ` pp_link`
- `LIST_EMPTY(head)` 检查链表是否为空 (有无可供分配的空页) `(head)->lh_first == NULL`
- `LIST_FIRST(head)` 取出链表头 `(head)->lh_first`
- `LIST_FOREACH(var,head,field)` 遍历列表 (需要预先定义一个循环变量) `for((var) = LIST_FIRST((head)); (var); (var) = LIST_NEXT((var),field))` field 是 `pp_link` 字段
- `LIST_INIT` 初始化链表 `LIST_FIRST((head))=NULL`
- `LIST_NEXT(elm)` 取出 elm 后面的节点 `((elm)->field.le_next)`
- `LIST_INSERT_AFTER(listelm, elm, field)` 在 ` listelm ` 后面插入 `elm`
- `LIST_INSERT_BEFORE(listelm, elm, field)` 在 ` listelm ` 前面插入 `elm`
- `LIST_INSERT_HEAD` 在 `listelm` 头部插入 `elm`
- `LIST_REMOVE` 删除 `elm`
```c
if (LIST_NEXT((elm), field) != NULL)          \                       
	LIST_NEXT((elm), field)->field.le_prev = (elm)->field.le_prev; \
*(elm)->field.le_prev = LIST_NEXT((elm), field);         
```
---
## `mmu.h`
```c
/*
 * Part 1.  Page table/directory defines.
 */
NASID 256 （可能）表示地址空间标识符（ASID）的数量，用于TLB管理
PAGE_SIZE 4096 页面大小 4KB，2^12B，如0x80001000 =页面=> 0x80001
PTMAP PAGE_SIZE 一个页表项（PTE）映射的物理内存大小 4KB, 2^12B
PDMAP (4 * 1024 * 1024) 一个页目录项（PDE）映射的物理内存大小为 4MB, 2^22B
PGSHIFT 12 页表映射位数，用于确定虚拟/物理地址中页号所需的位移量
PDSHIFT 22 页目录映射位数，用于确定虚拟/物理地址中页目录索引的位移量
PDX(va) ((((u_long)(va)) >> PDSHIFT) & 0x03FF) 页目录项索引编号，如0x80400000 => 0100000000
PTX(va) ((((u_long)(va)) >> PGSHIFT) & 0x03FF) 页表项索引编号，如0x80400000 => 1000000000
PTE_ADDR(pte) (((u_long)(pte)) & ~0xFFF) 从页表项或页目录项中提取物理页基地址，如0x12345678 => 0x12345000
PTE_FLAGS(pte) (((u_long)(pte)) & 0xFFF) 从页表项或页目录项中提取标志位（低12位），如0x12345678 => 0x00000678

PPN(pa) (((u_long)(pa)) >> PGSHIFT) 获取物理页号
VPN(va) (((u_long)(va)) >> PGSHIFT) 获取虚拟页号

PTE_HARDFLAG_SHIFT 6 PTE/PDE项中Software Flag占位

PTE_G (0x0001 << PTE_HARDFLAG_SHIFT) 全局位Global bit。若设置，TLB条目匹配时不检查ASID，即所有进程共享
PTE_V (0x0002 << PTE_HARDFLAG_SHIFT) 有效位Valid bit。若为0，访问该页触发TLB异常
PTE_D (0x0004 << PTE_HARDFLAG_SHIFT) 写使能位Dirty bit。若为0，写操作触发TLB修改异常
PTE_C_CACHEABLE (0x0018 << PTE_HARDFLAG_SHIFT) 控制缓存策略（缓存/非缓存）
PTE_C_UNCACHEABLE (0x0010 << PTE_HARDFLAG_SHIFT) 控制缓存策略（缓存/非缓存）

#define KUSEG 0x00000000U
#define KSEG0 0x80000000U
#define KSEG1 0xA0000000U
#define KSEG2 0xC0000000U

KERNBASE 0x80020000 内核代码的起始虚拟地址
ULIM 0x80000000 用户空间与内核空间的分界

/*
 * Part 3.  Our helper functions.
 */
typedef u_long Pde;
typedef u_long Pte;

PADDR(kva) 将内核虚拟地址转化为物理地址，若虚拟地址小于内核与用户空间分界，则panic
KADDR(pa) 将物理地址转化为内核的虚拟地址，若物理页号大于页总量，则panic
assert(x) 断言，否则panic
```
## `type.h`
```c
#define ROUND(a, n) (((((u_long)(a)) + (n)-1)) & ~((n)-1)) 地址 a，页大小 n，得到向上取整的页初始地址，即下一页的页初始地址
#define ROUNDDOWN(a, n) (((u_long)(a)) & ~((n)-1)) 地址 a，页大小 n，得到向下取整的页初始地址，即当前页的初始地址
```
