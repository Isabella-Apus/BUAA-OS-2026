#include <asm/asm.h>

.text
EXPORT(_start) # 将_START符号导出，其为入口地址
.set at # 允许使用$at寄存器
.set reorder # 允许流水线优化重排

	mtc0    zero, CP0_STATUS # 协处理器C0赋值为0，关闭所有中断并清除处理器状态
	li      sp, 0x80400000 # 设置栈空间，划定栈的起始位置
	jal     main # 跳转到main函数
	j       m_halt # main函数执行完正常退出后，进入一个死循环，防止程序跑飞
