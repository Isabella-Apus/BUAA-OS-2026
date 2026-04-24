#include <env.h>
#include <pmap.h>
#include <printk.h>
#include <trap.h>

extern void handle_int(void);
extern void handle_tlb(void);
extern void handle_sys(void);
extern void handle_mod(void);
extern void handle_reserved(void);
extern void handle_adel(void);
extern void handle_ades(void);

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

/* Overview:
 *   The fallback handler when an unknown exception code is encountered.
 *   'genex.S' wraps this function in 'handle_reserved'.
 */
void do_reserved(struct Trapframe *tf) {
	print_tf(tf);
	panic("Unknown ExcCode %2d", (tf->cp0_cause >> 2) & 0x1f);
}

void do_adel(struct Trapframe *tf){
	u_long va=tf->cp0_epc;
	u_long kva = KADDR(va2pa(curenv->env_pgdir, va) | (va & 0xfff));
	u_int *instr = (int *)kva;
	u_int opcode = (*instr >> 26) & 0x3f;
	u_int rt = (*instr >> 16) & 0x1f;
	u_int rs = (*instr >> 21) & 0x1f;
	u_int imm = *instr & 0xffff;
	if(opcode == 0x23){
		u_int extend_imm =imm;
		if(imm & 0x8000) extend_imm |= 0xffff0000;
		u_int loc = tf->regs[rs] + extend_imm;
		u_int offset = loc & ~0x3;
		u_int new_imm = offset - tf->regs[rs];
		u_int new_inst = (*instr & (~0xffff)) | new_imm;
		*instr = new_inst;
		printk("AdEL handled, new imm is : %04x\n", new_inst & 0xffff);
	}
}

void do_ades(struct Trapframe *tf){
	u_long va=tf->cp0_epc;
	u_long kva = KADDR(va2pa(curenv->env_pgdir, va) | (va & 0xfff));
	u_int *instr = (int *)kva;
	u_int opcode = (*instr >> 26) & 0x3f;
	u_int rt = (*instr >> 16) & 0x1f;
	u_int rs = (*instr >> 21) & 0x1f;
	u_int imm = *instr & 0xffff;
	if(opcode == 0x2b){
		u_int extend_imm =imm;
		if(imm & 0x8000) extend_imm |= 0xffff0000;
		u_int loc = tf->regs[rs] + extend_imm;
		u_int offset = loc & ~0x3;
		u_int new_imm = offset - tf->regs[rs];
		u_int new_inst = (*instr & (~0xffff)) | new_imm;
		*instr = new_inst;
		printk("AdES handled, new imm is : %04x\n", new_inst & 0xffff);
	}
}
