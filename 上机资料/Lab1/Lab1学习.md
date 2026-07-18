# Makefile 目录

- [[#ELF|ELF]]
- [[#MIPS 内存布局|MIPS 内存布局]]
- [[#从零开始搭建 MOS|从零开始搭建 MOS]]
- [[#`printk`|`printk`]]
- [[#Exercise 1.1|Exercise 1.1]]
- [[#Exercise 1.2|Exercise 1.2]]
- [[#Exercise 1.3|Exercise 1.3]]
- [[#Exercise 1.4|Exercise 1.4]]
- [[#串讲|串讲]]
	- [[#串讲#ELF|ELF]]
	- [[#串讲#Makefile （MOS）|Makefile （MOS）]]
	- [[#串讲#`Linker-Scripts`（`kernel.lds`）|`Linker-Scripts`（`kernel.lds`）]]
	- [[#串讲#`start.S`|`start.S`]]
	- [[#串讲#`mips_init`|`mips_init`]]
	- [[#串讲#`printk`|`printk`]]

```Makefile
$(mos_elf): $(modules) # 调用链接器 $(LD) 链接所有目标文件
	$(LD) $(LDFLAGS) -o $(mos_elf) -N -T $(link_script) $(objects)
```
请使用链接器 `$(LD)`，按照 `$(link_script)` 这张图纸，把这一堆 `$(objects)` 零件组装起来。注意使用 -N模式简化内存布局，最后把生成的成品命名为 `$(mos_elf)`。

```Makefile
$(modules): # 进入各个子目录进行 make
	$(MAKE) --directory=$@
clean:
	for d in $(modules); do \
		$(MAKE) --directory=$$d clean; \
	done; \
	rm -rf *.o *~ $(mos_elf)
```
`$@` 代表目标文件，这里即 `$(modules)`；`--directory` 相当于 `cd` 进入子目录进行 `$(MAKE)` 作用等同于 `-C`；`$$d` 由 Makefile 吃掉一个 `$`, 传给 shell `$d` 代表变量 d 的取值，看到 `$$` 说明这是在 Makefile 中使用 Shell 命令
注意：Make 会为每一行单独起一个 Shell 进程，所以在写到多行的循环/分支语句时需要写在一行当中，可以在末尾加上 `\` 表示是一行，在普通 Shell 脚本中用换行符表示命令的结束，这里逻辑上是一行需要加 `;` 来表示命令结束，如 `clean;` 和 `done;`

`=` 递归展开赋值（变量值被使用时展开）
`:=` 立即展开赋值（变量值在赋值时立即展开），若被展变量尚未定义，则赋为 0
```Makefile
A = $(B)
B = hello # 使用时$(A)=hello
C := $(D)
D = hello # $(C)为空，用的时候一定考虑赋值顺序
```
# ELF
节(Section)是面向链接器的，段(Segment)是面向操作系统加载器的
段是读写权限一致的几节打包在一起
ELF 的文件头就是一个存了关于 ELF 文件信息的结构体

Elf 32_Shdr 中的 `sh_addr` 是这个节要在程序运行时加载到内存时的位置，其在内存中的起始位置，是个虚拟地址，如果该节不需要加载到内存中其恒为 0
`sh_offset` 是该节的第一个字节相对于 ELF 文件开头的距离
`sh_entsize` 是固定条目的大小（如该节是个表）
`sh_addralign` 地址对齐约束，0 或 2 的倍数

| 节类型 (sh_type)         | sh_link 的含义                      | sh_info 的含义                        |
| --------------------- | -------------------------------- | ---------------------------------- |
| 符号表 (`SHT_SYMTAB`)    | 相关联的**字符串表**的节索引 (Section Index) | 最后一个**局部符号**的索引加 1                 |
| 重定位表 (`SHT_REL`)      | 相关联的**符号表**的节索引                  | 该重定位操作**所作用的节**的索引 (比如作用于 `.text`) |
| 动态链接表 (`SHT_DYNAMIC`) | 该节所用到的**字符串表**的节索引               | 0                                  |
| 其他类型                  | 通常为 0 (SHN_UNDEF)                | 通常为 0                              |
`readelf [option(s)] <elf-file(s)>`
# MIPS 内存布局
![[Lab1学习-1.png|475]]
`.` 是位置计数器，`.=0x10000` 意思是把当前位置挪到这个地址，注意赋值语句后面有 `;`, 其他没有
`.text : { *(.text) }` 把所有编译好的 `.o` 文件里的代码(即这些 `.o` 文件的 `.text` 段) 全部堆起来放在 `0x10000` 位置处

命令 `objdump` 的使用
- `--section=` 表示仅处理某一节的内容
- `--disassemble`

Linker Script 文件编辑时 `=` 和 `:` 两边要有空格
# 从零开始搭建 MOS
`lab-ge = $(shell [ "$$(echo $(lab)_ | cut -f1 -d_)" -ge $(1) ] && echo true)` 这是一个宏/函数，通过 `$(call lab-ge,数字)` 来使用
`$(shell )` 表明是个 shell 命令
`$$` 在 Makefile 中写 shell 命令的引用 `$`，必须通过 `$$` 来转义
`echo $(lab)_` 确保一定有 `_`
`cut -f1 -d_` 以 `_` 为分隔符取第一部分
`-ge $(1)` 判断是否大于等于输入的参数
只有前面的比较成立，后面 `echo true` 才会执行

需要先将 `$(modules)` 和 `$(user_modules)` 赋值给 `objects` ，因为内核程序用 `.o` 链接，用户程序用 `.x` 链接
# `printk`
关于可变参数：`printk` 负责初始化可变参数(`va_start`) 并将其交给 `vprintfmt`，`vprintfmt` 内部会遍历 `fmt` 字符串，每当看到一个 `%d` 或 `%s` 时，它**内部**会调用 `va_arg` 来从 `ap` 中取出一个参数进行格式化


# Exercise 1.1
```c
Elf32_Ehdr *ehdr = (Elf32_Ehdr *)binary; //binary是const void *
const void *sh_table;
sh_table = binary + ehdr->e_shoff;  //这里不能写成是ehdr+ehdr->e_shoff
```
因为 `binary` 是 `void *` 步长为 1 字节，+ `ehdr->e_shoff` 是向后偏移了 `ehdr->e_shoff` 个字节
而 `ehdr` 是 `Elf32_Ehdr *` 步长为 52 字节，+ `ehdr->e_shoff` 是向后偏移了 `ehdr->e_shoff` $*52$ 个字节

测试数据后面有很多输出地址是 0 x 0，因为这些节不需要加载到内存中，这些节的内容只给链接器或调试器看，如 `.debug`

# Exercise 1.2
Linker Script 文件编辑时 `=` 和 `:` 两边要有空格
赋值语句后面有 `;`, 其他没有

# Exercise 1.3
`sp` 寄存器应该设置到内核栈空间(kernel Stack)中，注意栈是向下生长的

# Exercise 1.4
注意 padc 是直接传进 `print_num` 参数里的，会在 `print_num` 中直接使用，所以应该是空格或者 0
`print_num` 函数：`print_num(out,data,num,进制,是否为负,长度,左对齐,多余填充,进制大小写)`
对齐规则：
- 右对齐（全局反转）
	- 空格填充：把数字（和符号）存入 `buf`，在后面补全用空格长度，再全部反转
	- 0 填充无负号：先存入数字，再填充 0，最后反转
	- 0 填充有负号：先存入数字，再用 0 填充到长度-1，最后是符号，最后全部反转
- 左对齐（局部反转），要求不能为 0 填充，先存数字（和符号）再用空格补全长度，最后把数字和符号部分反转 `end = actualLength - 1`
辅助函数 `print_str` 、`print_num` 、`print_char` 均有下述代码，说明如果没有特殊说明，`width` 可以直接填 0
```c
if (length < actualLength) {
        length = actualLength;
}
```

# 串讲
## ELF
注意一下 `ELF32_Half` 是 16 位(2 字节)，`ELF32_Word` `Elf32_Addr` `Elf32_Off` 这些都是 32 位（4 字节）
```c
#define EI_NIDENT (16)
typedef struct {
	unsigned char e_ident[EI_NIDENT]; /* Magic number and other info */
	Elf32_Half e_type;		  /* Object file type */
	Elf32_Half e_machine;		  /* Architecture */
	Elf32_Word e_version;		  /* Object file version */
	Elf32_Addr e_entry;		  /* Entry point virtual address */
	Elf32_Off e_phoff;		  /* Program header table file offset */
	Elf32_Off e_shoff;		  /* Section header table file offset */
	Elf32_Word e_flags;		  /* Processor-specific flags */
	Elf32_Half e_ehsize;		  /* ELF header size in bytes */
	Elf32_Half e_phentsize;		  /* Program header table entry size */
	Elf32_Half e_phnum;		  /* Program header table entry count */
	Elf32_Half e_shentsize;		  /* Section header table entry size */
	Elf32_Half e_shnum;		  /* Section header table entry count */
	Elf32_Half e_shstrndx;		  /* Section header string table index */
} Elf32_Ehdr;
```
ELF 头 `Elf32_Ehdr` 中的 `e_ident` 前四位是 Magic Number（0x 7F 45 4C 46），第五位是 32 位/64 位文件（01 是 32 位，02 是 64 位），第六位是大小端序（01 是小端序，02 是大端序）
`e_type` 是文件类型：0 是未知类型、1 是 `.o` 文件，2 是可执行文件，3 是 `.so` 文件
`e_entry` CPU 执行第一条指令的入口点地址
`e_phoff` 第一个段头的位置，`e_phentsize` 段头的大小，`e_phnum` 段头的数量
`e_shoff` 第一个节头的位置，`e_shentsize` 节头的大小，`e_shnum` 节头的数量
`e_ehsize` 是 ELF 头的大小（第一个段头紧挨着 ELF 头，= `e_phoff`）
```c
typedef struct {
	Elf32_Word sh_name;	 /* Section name */
	Elf32_Word sh_type;	 /* Section type */
	Elf32_Word sh_flags;	 /* Section flags */
	Elf32_Addr sh_addr;	 /* Section addr */
	Elf32_Off sh_offset;	 /* Section offset */
	Elf32_Word sh_size;	 /* Section size */
	Elf32_Word sh_link;	 /* Section link */
	Elf32_Word sh_info;	 /* Section extra info */
	Elf32_Word sh_addralign; /* Section alignment */
	Elf32_Word sh_entsize;	 /* Section entry size */
} Elf32_Shdr;
```
`sh_offset` 是该节在 ELF 文件中的位置，`sh_size` 是该节的大小
`sh_addr` 是该节被加载到内存中时应被放置的虚拟地址
```c
typedef struct {
	Elf32_Word p_type;   /* Segment type */
	Elf32_Off p_offset;  /* Segment file offset */
	Elf32_Addr p_vaddr;  /* Segment virtual address */
	Elf32_Addr p_paddr;  /* Segment physical address */
	Elf32_Word p_filesz; /* Segment size in file */
	Elf32_Word p_memsz;  /* Segment size in memory */
	Elf32_Word p_flags;  /* Segment flags */
	Elf32_Word p_align;  /* Segment alignment */
} Elf32_Phdr;
```
一共有八个字段，共 32 个字节
`p_type`：等于 1 的时候意味着类型是 `PT_LOAD` 说明整个字段在装载的时候需要装载到内存中
`p_offset`：该段在 ELF 文件中的位置
`p_vaddr` 装载到内存中的虚拟地址，`p_paddr` 装载到内存中的物理地址
`p_filesz` 段在文件中的大小，`p_memsz` 段装载到内存中的大小，$filesz \leq memsz$
	`.bss` 存储未初始化的(默认为 0) 全局变量，在 ELF 中不记录，在内存中需要预留位置，`memsz=filesz+sizeof(.bss)`
	
遍历：从第一个段/节头开始，每次加 off，一共加 entsize 次，就能找到每个段/节头的位置，再从中提取需要打印的对象

## Makefile （MOS）
`make && make run`：`&&` 代表前一个正确执行后才会执行后一个
`make` ：先执行 `make clean` 再执行 `make target/mos`
![[Lab1学习-1.jpg]]
## `Linker-Scripts`（`kernel.lds`）
作用：定义每个节的装载位置，程序执行的入口
`.` 是变量，用于指定当前位置
`.text : { *(.text) }` 把该段定义在. 代表的位置处，并且把 `.` 向后移动到该段结尾的位置
`bss_start = .;` 记录某个地址位置，后续使用
`ENTRY(_start)` 指定程序运行入口，这里的 `_start` 是 `start.S`（其第一句有 `EXPORT(_start)`）
## `start.S`
1. 清空 `.bss` 段中的所有内容
2. 将 `CP0_STATUS` 置为 0，暂停接受所有中断指令
3. 设置栈寄存器 `sp` 的初始值，设置栈空间
4. `j mips_init` 跳转到 `mips_init` 并不跳转回来
## `mips_init`
Lab 1 中里面有一个 `pirntk` 函数调用
## `printk`
变长参数 (参数中的 `...`) 相关：
- 定义 `va_list ap;`
- 初始化赋值 `va_start(ap,fmt);`
- 读取下一个参数 `va_arg(ap,参数类型);`
- 结束释放 `va_end(ap);`
但是其不知道一共有多少个参数

参数 `void* data` 如果不是写到外设装备而是写到某个具体的数组等（只有在 `out(data,...)` 中使用到了 data），如果是外设设备就传一个 NULL

左右对齐与填充：左对齐 `-`，`ladjust=1`，右对齐 `ladjust=0`；填充 `0`，`padc='0'` 否则默认 `padc=' '`；`-` 和 `0` 不能同时出现
宽度：默认为 0，如果有数字则填充，宽度小于输出宽度**不会进行截断**
数字类型：默认为 int，`long_flag=0`，有 `l` 数字类型为 `long int`，`long_flag=1`，在读入 `va_arg` 的时候要注意限定类型

只有十进制的时候 `neg_flag` 有用会有负数的情况，其他进制不需要考虑负数
只有十六进制有大小写的问题

读入 char 型的时候也得读入 int，即 `va_arg(ap,)` 后面这个类型不能是 char
`c=(char)va_arg(ap,int);`
但是读入 string 的时候可以是 `char *`
`s=(char *)va_arg(ap,char *);`