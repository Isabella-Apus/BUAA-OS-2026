#include <env.h>
#include <pmap.h>
#include <printk.h>
#include <trap.h>

extern void handle_int(void);
extern void handle_tlb(void);
extern void handle_sys(void);
extern void handle_mod(void);
extern void handle_reserved(void);
extern void handle_bp(void);

void (*exception_handlers[32])(void) = {
    [0 ... 31] = handle_reserved,
    [0] = handle_int,
    [2 ... 3] = handle_tlb,
	[9] = handle_bp,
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

void do_bp(struct Trapframe *tf){
	u_long va = tf->cp0_epc;
	Pte *pte;
	page_lookup(curenv->env_pgdir, va, &pte);
	u_long pa = PTE_ADDR(*pte) | (va & 0xfff);
	u_long kva = KADDR(pa);
	u_int *instr = (int *)kva;
	u_int opcode = (*instr >> 26) & 0x3f;
	u_int funct = *instr & 0x3f;
	u_int code = (*instr >> 6) & 0xfffff;
	u_long nextva = tf->cp0_epc +4;
	page_lookup(curenv->env_pgdir, nextva, &pte);
	u_long nextpa = PTE_ADDR(*pte) | (nextva & 0xfff);
	u_long nextkva = KADDR(nextpa);
	u_int *nextinstr = (int *)nextkva;
	switch(code){
		case 0x0:
			printk("Break skip!\n");
			break;
		case 0x6:
			short nextimm = *nextinstr & 0xffff;
			short target = nextimm >> 2;
			short new_imm =0;
			if(target < 0){
				new_imm=0;
			}else if(target >= tf->regs[4]){
				new_imm = (short)tf->regs[4]-1;
			}
			new_imm = new_imm<<2;
			(*nextinstr) = (*nextinstr & 0xffff0000) | new_imm;
			printk("Out of bounds handled, new imm is : %04x!\n", new_imm);	// new_imm为替换后的立即数
			break;
		case 0x7:
			u_int nextrt = (*nextinstr >> 16) & 0x1f;
			tf->regs[nextrt] = 2;
			printk("Divide by zero handled!\n");
			break;
	}
	tf->cp0_epc+=4;
}
