void mips_init(u_int argc, char **argv, char **penv, u_int ram_low_size) {
	unsigned int u_basic;
	char c_basic;
	char s_basic[30];

	printk("=== Basic Tests ===\n");

	// 基础测试 1：单独测试 %u (测试前导空格过滤和 '+' 号识别)
	// 模拟键盘输入："   +8906X" (注意：遇到非数字 'X' 时停止解析)
	scank("%u", &u_basic);
	printk("\n");
	printk("Basic %%u: %d\n", u_basic);

	printk("Finished 1st scank\n");

	// 基础测试 2：单独测试 %c (考察是否能正确拿到上一步残留的字符)
	// 接上文，此时缓冲区里留着 'X'，%c 应当直接读出 'X'，并清空状态。
	// 如果后续继续输入换行，下次会重新要数据。
	scank("%c", &c_basic);
	printk("\n");
	printk("Basic %%c: '%c'\n", c_basic);

	printk("Finished 2nd scank\n");

	// 基础测试 3：单独测试 %s (测试前导空白过滤和遇到空白符停止)
	// 模拟键盘输入："    MOS_Kernel  "
	scank("%s", s_basic);
	printk("\n");
	printk("Basic %%s: [%s]\n", s_basic);

	printk("Finished 3rd scank\n");

	halt();
}
