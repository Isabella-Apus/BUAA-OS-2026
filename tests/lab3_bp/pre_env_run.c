static inline void pre_env_run(struct Env *e) {
	struct Trapframe *tf = (curenv == e) ? (struct Trapframe *)KSTACKTOP - 1 : &e->env_tf;
	u_int epc = tf->cp0_epc;
	if (epc == 0x400180) {
		int ret = tf->regs[2];
		if (ret == 0) {
			printk("Test Passed!\n");
		}
		if ((ret & 0x1) != 0) {
			printk("\nDon't skip lw!\n");
		}
		if ((ret & 0x2) != 0) {
			printk("\nOut of bounds is handled wrongly!\n");
		}
		if ((ret & 0x4) != 0) {
			printk("\nDivisor remains 0!\n");
		}
		if ((ret & 0x8) != 0) {
			printk("\nDivisor doesn't change to 2!\n");
		}
		env_destroy(e);
		schedule(0);
	}
}
