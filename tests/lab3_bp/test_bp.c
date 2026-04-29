#define _BUILD_BREAK_USER()                                                                        \
	do {                                                                                       \
		asm volatile(".word 0x0d\n");                                                      \
	} while (0)

#define _BUILD_BREAK_DIV0(__rs, __rt, __vs, __vt)                                                  \
	do {                                                                                       \
		asm volatile(".set noreorder\n\t"                                                  \
			     "move $" #__rs ", %1\n\t"                                             \
			     "move $" #__rt ", %2\n\t"                                             \
			     "bne $" #__rt ", $zero, 1f\n\t"                                       \
			     "nop\n\t"                                                             \
			     ".word (((0x7) << 6) | 0x0d)\n\t"                                     \
			     "1:\n\t"                                                              \
			     ".word ((0 << 26) | (" #__rs " << 21) | (" #__rt " << 16) | "         \
			     "(0 << 11) | (0 << 6) | 0x1a)\n\t"                                    \
			     "move %0, $" #__rt "\n\t"                                             \
			     ".set reorder\n\t"                                                    \
			     : "=r"(__vt)                                                          \
			     : "r"(__vs), "r"(__vt)                                                \
			     : "memory");                                                          \
	} while (0)

#define _BUILD_OOB_BREAK_LW(__dst, __base_ptr, __index, __len)                                     \
	do {                                                                                       \
		asm volatile("move $a0, %1\n\t"                                                    \
			     ".word (((0x6) << 6) | 0x0d)\n\t"                                     \
			     "lw %0, " #__index "*4(%2)\n\t"                                       \
			     : "=r"(__dst)                                                         \
			     : "r"(__len), "r"(__base_ptr)                                         \
			     : "$a0", "memory");                                                   \
	} while (0)

#define _BUILD_OOB_BREAK_SW(__rt_val, __base_ptr, __index, __len)                                  \
	do {                                                                                       \
		asm volatile("move $a0, %0\n\t"                                                    \
			     ".word (((0x6) << 6) | 0x0d)\n\t"                                     \
			     "sw %1, " #__index "*4(%2)\n\t"                                       \
			     :                                                                     \
			     : "r"(__len), "r"(__rt_val), "r"(__base_ptr)                          \
			     : "$a0", "memory");                                                   \
	} while (0)

#define BIT(x) (1 << (x))

int main() {
	unsigned int ret = 0;
	// user break
	_BUILD_BREAK_USER();

	// oob break
	int array[5] = {0, 1, 2, 3, 4};
	int len = 5;
	int dst = 5;
	_BUILD_OOB_BREAK_LW(dst, array, -1, len);
	if (dst == 5) {
		ret |= BIT(0);
	} else if (dst != 0) {
		ret |= BIT(1);
	}

	// div0 break
	int rs, rt;
	rs = 0x1;
	rt = 0x0;
	_BUILD_BREAK_DIV0(8, 9, rs, rt);
	if (rt == 0) {
		ret |= BIT(2);
	} else if (rt != 2) {
		ret |= BIT(3);
	}
	return ret;
}
