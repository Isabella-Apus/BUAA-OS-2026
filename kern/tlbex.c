#include <bitops.h>
#include <env.h>
#include <pmap.h>
#include <dirtyqueue.h>

/* Lab 2 Key Code "tlb_invalidate" */
/* Overview:
 *   Invalidate the TLB entry with specified 'asid' and virtual address 'va'.
 *
 * Hint:
 *   Construct a new Entry HI and call 'tlb_out' to flush TLB.
 *   'tlb_out' is defined in mm/tlb_asm.S
 */
void tlb_invalidate(u_int asid, u_long va) {
	tlb_out((va & ~GENMASK(PGSHIFT, 0)) | (asid & (NASID - 1)));
}
/* End of Key Code "tlb_invalidate" */

static void passive_alloc(u_int va, Pde *pgdir, u_int asid) {
	struct Page *p = NULL;

	if (va < UTEMP) {
		panic("address too low");
	}

	if (va >= USTACKTOP && va < USTACKTOP + PAGE_SIZE) {
		panic("invalid memory");
	}

	if (va >= UENVS && va < UPAGES) {
		panic("envs zone");
	}

	if (va >= UPAGES && va < UVPT) {
		panic("pages zone");
	}

	if (va >= ULIM) {
		panic("kernel address");
	}

	panic_on(page_alloc(&p));
	panic_on(page_insert(pgdir, asid, p, PTE_ADDR(va), (va >= UVPT && va < ULIM) ? 0 : PTE_D));
}

/* Overview:
 *  Refill TLB.
 */
void _do_tlb_refill(u_long *pentrylo, u_int va, u_int asid) {
	tlb_invalidate(asid, va);
	Pte *ppte;
	/* Hints:
	 *  Invoke 'page_lookup' repeatedly in a loop to find the page table entry '*ppte'
	 * associated with the virtual address 'va' in the current address space 'cur_pgdir'.
	 *
	 *  **While** 'page_lookup' returns 'NULL', indicating that the '*ppte' could not be found,
	 *  allocate a new page using 'passive_alloc' until 'page_lookup' succeeds.
	 */

	/* Exercise 2.9: Your code here. */
	while(page_lookup(cur_pgdir,va,&ppte)==NULL){
		passive_alloc(va, cur_pgdir, asid);
	}

	ppte = (Pte *)((u_long)ppte & ~0x7);
	pentrylo[0] = ppte[0] >> 6;
	pentrylo[1] = ppte[1] >> 6;
}

#if !defined(LAB) || LAB >= 4
/* Overview:
 *   This is the TLB Mod exception handler in kernel.
 *   Our kernel allows user programs to handle TLB Mod exception in user mode, so we copy its
 *   context 'tf' into UXSTACK and modify the EPC to the registered user exception entry.
 *
 * Hints:
 *   'env_user_tlb_mod_entry' is the user space entry registered using
 *   'sys_set_user_tlb_mod_entry'.
 *
 *   The user entry should handle this TLB Mod exception and restore the context.
 */
/*void do_tlb_mod(struct Trapframe *tf) {
	struct Trapframe tmp_tf = *tf;

	if (tf->regs[29] < USTACKTOP || tf->regs[29] >= UXSTACKTOP) {
		tf->regs[29] = UXSTACKTOP;
	}
	tf->regs[29] -= sizeof(struct Trapframe);
	*(struct Trapframe *)tf->regs[29] = tmp_tf;
	Pte *pte;
	page_lookup(cur_pgdir, tf->cp0_badvaddr, &pte);
	if (curenv->env_user_tlb_mod_entry) {
		tf->regs[4] = tf->regs[29];
		tf->regs[29] -= sizeof(tf->regs[4]);
		// Hint: Set 'cp0_epc' in the context 'tf' to 'curenv->env_user_tlb_mod_entry'.
		 Exercise 4.11: Your code here. 
		tf->cp0_epc = curenv->env_user_tlb_mod_entry;

	} else {
		panic("TLB Mod but no user handler registered");
	}
}
*/
void do_tlb_mod(struct Trapframe *tf) {
    // 1. 获取发生页写入异常的页面
    Pte *pte;
    page_lookup(cur_pgdir, tf->cp0_badvaddr, &pte);
    assert((pte != NULL));

    // 2. 保存异常现场（陷阱帧）
    struct Trapframe tmp_tf = *tf;

    if ((*pte & PTE_COW) != 0) {
        // 3. 处理 CoW 页面
        if (tf->regs[29] < USTACKTOP || tf->regs[29] >= UXSTACKTOP) {
            tf->regs[29] = UXSTACKTOP;
        }

        tf->regs[29] -= sizeof(struct Trapframe);
        *(struct Trapframe *)tf->regs[29] = tmp_tf;

        if (curenv->env_user_tlb_mod_entry) {
            tf->regs[4] = tf->regs[29];
            tf->regs[29] -= sizeof(tf->regs[4]);
            // Hint: Set 'cp0_epc' in the context 'tf' to 'curenv->env_user_tlb_mod_entry'.
            tf->cp0_epc = curenv->env_user_tlb_mod_entry;
        } else {
            panic("TLB Mod but no user handler registered");
        }
    } else if ((*pte & PTE_LOG) != 0) {
        // 4. 处理脏页追踪页面
        // Precondition: `log_queue` 非满
        assert(!dirty_is_full(&curenv->log_queue));

        // 5. 去除触发页面的脏页追踪标志，重新添加可写标志
        // Lab4-Extra: Your code here. (15 / 19)
		(*pte) &= ~PTE_LOG;
		(*pte) |= PTE_D;

        // 6. 刷新 TLB：在更新页表项后，需要使用 `tlb_invalidate` 函数将 TLB 中的旧映射无效化
        // Lab4-Extra: Your code here. (16 / 19)
		tlb_invalidate(curenv->env_asid, tf->cp0_badvaddr);

        // 7. 将脏页的起始地址添加到脏页队列中
        // HINT: 使用 `ROUNDDOWN(a, n)` 宏，可以将整数 a 向下对齐到整数 n，该宏返回对齐后的值
        // Lab4-Extra: Your code here. (17 / 19)
		dirty_add(&curenv->log_queue, ROUNDDOWN(tf->cp0_badvaddr, PAGE_SIZE));

        // 8. 若队列已满
        if (dirty_is_full(&curenv->log_queue)) {
            // 是否设置了用户态脏页处理程序？
            if (curenv->log_entry != 0) {
                // 若队列已满，且已经设置用户态脏页处理程序

                // 9. 设置异常栈指针
                if (tf->regs[29] < USTACKTOP || tf->regs[29] >= UXSTACKTOP) {
                    tf->regs[29] = UXSTACKTOP;
                }

                // 10. 在异常栈上分配保存陷阱帧的空间，并写入陷阱帧
                tf->regs[29] -= sizeof(struct Trapframe);
                *(struct Trapframe *)tf->regs[29] = tmp_tf;

                // 11. 记录保存的陷阱帧的起始地址
                u_long user_tf_addr = tf->regs[29];

                // 12. 在异常栈上分配保存脏页记录的空间
                // HINT: 我们总是假定用户异常栈上有足够的空间来容纳陷阱帧和所有脏页记录
                // HINT: 你可以参考“10. 在异常栈上分配保存陷阱帧的空间”的方式进行分配，注意分配的空间应当能保存下所有脏页
                // HINT: 脏页队列的容量为 ENV_MAX_DIRTY_LOG_COUNT （dirtyqueue.h）
                // HINT: 将脏页记录按照一维数组的形式复制到用户异常栈，每个元素的大小为 sizeof(u_long)
                // Lab4-Extra: Your code here. (18 / 19)
				tf->regs[29] -= ENV_MAX_DIRTY_LOG_COUNT * sizeof(u_long);

                // 13. 记录脏页记录的起始地址
                u_long user_log_addr = tf->regs[29];

                // 14. 逐一将脏页记录出队，并写入异常栈上分配的空间中
                // HINT: 代码执行到此处，前提条件是脏页队列已满
                // HINT: 脏页队列的容量为 ENV_MAX_DIRTY_LOG_COUNT （dirtyqueue.h）
                // Lab4-Extra: Your code here. (19 / 19)
				for(int i=1;i<=ENV_MAX_DIRTY_LOG_COUNT;i++){
					*(u_long *)(user_tf_addr+i*sizeof(u_long))=dirty_remove(&curenv->log_queue);
				}

                // 15. 设置陷阱帧的 a0 寄存器为保存的陷阱帧的起始地址
                tf->regs[4] = user_tf_addr;
                // 16. 设置陷阱帧的 a1 寄存器为脏页记录的起始地址
                tf->regs[5] = user_log_addr;

                tf->regs[29] -= 2 * sizeof(tf->regs[4]);
                // 17. 设置返回地址
                tf->cp0_epc = curenv->log_entry;
            } else {
                // 若队列已满，且未经设置用户态脏页处理程序
                // 18. 从脏页队列中出队一个脏页记录（并丢弃），保证返回时脏页队列非满
                dirty_remove(&curenv->log_queue);
            }
        }
        // Postcondition: `log_queue` 非满

    } else {
        panic("Unexpected TLB Mod for va = 0x%08lx, epc = 0x%08lx, pte = 0x%08lx", tf->cp0_badvaddr, tf->cp0_epc, *pte);
    }
}
#endif

