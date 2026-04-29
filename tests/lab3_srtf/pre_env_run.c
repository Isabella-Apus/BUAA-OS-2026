static inline void pre_env_run(struct Env *e) {
	static int count = 0;
	if (count > MOS_SCHED_MAX_TICKS) {
		printk("%4d: ticks exceeded the limit %d\n", count, MOS_SCHED_MAX_TICKS);
		halt();
	}
	printk("%4d: %08x\n", count, e->env_id);
	count++;

	// 使用更大的数组以适应 ENVX(e->env_id) 可能返回的较大索引 (NENV通常为1024)
	static int flag[1024] = {0};
	struct Trapframe *tf = (curenv == e) ? (struct Trapframe *)KSTACKTOP - 1 : &e->env_tf;
	u_int epc = tf->cp0_epc;

	// 检查进程是否运行到结束地址
	if (epc == MOS_SCHED_END_PC && !flag[ENVX(e->env_id)] && (e->env_total_runtime == 0)) {
		printk("env %08x reached end pc: 0x%08x, $v0=0x%08x\n", e->env_id, epc,
		       tf->regs[2]);
		flag[ENVX(e->env_id)] = 1;
	}

	if (count > MOS_SCHED_MIN_TICKS) {
		int finished_count = 0;
		// 统计已结束的进程数量
		for (int i = 0; i < sizeof(flag) / sizeof(flag[0]); i++) {
			if (flag[i]) {
				finished_count++;
			}
		}
		// 本题创建了4个进程，但SRTF进程时间片耗尽后不再调度，只有2个RR进程能运行结束
		if (finished_count >= 2) {
			printk("test finished, halt mos!\n");
			halt();
		}
	}
}
