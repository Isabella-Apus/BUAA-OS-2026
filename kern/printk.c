#include <print.h>
#include <printk.h>
#include <trap.h>

/* Lab 1 Key Code "outputk" */
void outputk(void *data, const char *buf, size_t len) {
	for (int i = 0; i < len; i++) {
		printcharc(buf[i]);
	}
}
/* End of Key Code "outputk" */

/* Lab 1 Key Code "printk" */
void printk(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vprintfmt(outputk, NULL, fmt, ap);
	va_end(ap);
}
/* End of Key Code "printk" */

void inputk(void *data, char *buf, size_t len) {
    for (int i = 0; i < len; i++) {
        // 1. 轮询等待键盘输入，没有输入就死等
        while ((buf[i] = scancharc()) == '\0') {
        }

        // 2. 统一回车符：将 '\r' 转成 '\n'，方便后续的 vscanfmt 识别空白符
        if (buf[i] == '\r') {
            buf[i] = '\n';
        }

        // 3. 终端回显：读到了什么，就立刻印在屏幕上
        printcharc(buf[i]);
    }
}

void print_tf(struct Trapframe *tf) {
	for (int i = 0; i < sizeof(tf->regs) / sizeof(tf->regs[0]); i++) {
		printk("$%2d = %08x\n", i, tf->regs[i]);
	}
	printk("HI  = %08x\n", tf->hi);
	printk("LO  = %08x\n\n", tf->lo);
	printk("CP0.SR    = %08x\n", tf->cp0_status);
	printk("CP0.BadV  = %08x\n", tf->cp0_badvaddr);
	printk("CP0.Cause = %08x\n", tf->cp0_cause);
	printk("CP0.EPC   = %08x\n", tf->cp0_epc);
}

int scank(const char *fmt, ...){
	va_list ap;
	va_start(ap,fmt);
	int res=vscanfmt(inputk, NULL, fmt, ap);
	va_end(ap);
	return res;
}
