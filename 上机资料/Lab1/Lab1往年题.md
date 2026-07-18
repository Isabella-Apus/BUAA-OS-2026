# 2021
## Lab 1-1
### Exam
将program header里的offset和align输出

---
解答
和输出 section 一样的逻辑，注意搞懂每一步在干什么和指针的变化
```c
int readelf(const void *binary, size_t size){
	Elf32_Ehdr *ehdr = (Elf32_Ehdr *)binary; //设置整个头文件指针
	//检测是否是ELF文件
	if(!is_elf_format(binary, size)){
		fputs("not an elf file\n", stderr); 
		return -1;
	}
	const void *ph_table; //段的起始地址,注意一定要是const void *
	Elf32_Half ph_entry_count=ehdr->e_phnum; //程序头表表项数
	Elf32_Half ph_entry_size=ehdr->e_phentsize; //程序头表表项大小
	ph_table=binary+ehdr->e_phoff; //程序头表的第一项起始地址是整个头文件的起始地址+程序头表的偏移
	for(int i=0;i<ph_entry_count;i++){
		const Elf32_Phdr *phdr; //每一个程序头表项的指针
		phdr=(Elf32_Phdr *)((const void *)ph_table+i*ph_entry_size);
		printf("%d:0x%x,0x%x\n",i,phdr->p_offset,phdr->p_align); //输出offset和align，注意是十六进制，前面要加0x
	}
}
```
### Extra
我们知道，数据的存储分为大小端，并且elf header中的e_ident[5]指明了文件中的数据编码格式，你也可以在ELF手册中找到相关的信息。
现在，要你修改readelf.c文件，
当其解析大端存储的elf格式文件时，输出每个section的addr
当其解析小端存储的文件时，输出每个program的filesz和memsz
gexmul文件夹内的vmlinux文件以大端存储，readelf文件夹内testELF文件以小端存储，它们可以用于测试你改写的readelf文件的正确性。

---
解答：
- 取字节序：ELF 文件的字节序（endianness）存储在e_ident[5]，其中 1 代表小端，2 代表大端
- 翻转字节序：实验用的机器是小端存储（根据学长题解推测），如果是大端存储的话，直接读取会导致解析错误（如地址 `0x12345678`，大端存储为 `12 34 56 78`，小端存储为 `78 56 34 12`，如果不翻转直接读取的话，会认为大端存储的地址为 `0x78563412` 产生错误），需要按字节为单位（8 bits）进行翻转；
翻转算法 1：一个32位的integer，通过位运算，取得想要的字节，再左右移动，使得顺序改变即可
```c
#define REVERSE_32(n_n) \
	((((n_n)&0xff) << 24) | (((n_n)&0xff00) << 8) | (((n_n) >> 8) & 0xff00) | (((n_n) >> 24) & 0xff))

#define REVERSE_16(n_n) \
	((((n_n)&0xff) << 8) | (((n_n) >> 8) & 0xff))
```
翻转算法 2：先给个指向32bit的指针，把指针给强转成指向8bit，然后把这8bit一个一个通过 `*` 运算符拿出来，最后把8bit强转位32bit，拼接好就行
```c
uint32_t rvs_32(uint32_t* ptr) {
        u_char char1, char2, char3, char4;
        char1 = *((u_char*) ptr);
        char2 = *((u_char*) ptr + 1);
        char3 = *((u_char*) ptr + 2);
        char4 = *((u_char*) ptr + 3);
        return ((uint32_t) char1 << 24) + ((uint32_t) char2 << 16) + ((uint32_t) char3 << 8) + ((uint32_t) char4);
}

uint16_t rvs_16(uint16_t* ptr) {
        u_char char1, char2;
        char1 = *((u_char*) ptr);
        char2 = *((u_char*) ptr + 1);
        // char3 = *((U_char*) ptr + 2);
        // cahr4 = *((u_char*) ptr + 3);
        return ((uint16_t) char1 << 8) + ((uint16_t) char2);
}
```
- 哪些数据需要翻转：所有用于地址定位的都需要翻转，包括 `e_shnum`、`e_shentsize`、`e_shoff` 、`sh_addr`，但是 `binary` 不需要翻转，只有从 ELF 中取出的东西需要翻转
代码
```c
#include "kerelf.h"
#include <stdio.h>

#define r_32(v) (((v&0xff)<<24)|((v&0xff00)<<8)|((v>>8)&0xff00)|((v>>24)&0xff))
#define r_16(v) (((v&0xff)<<8)|((v>>8)&0xff))
int is_elf_format(u_char *binary)
{
        Elf32_Ehdr *ehdr = (Elf32_Ehdr *)binary;
        if (ehdr->e_ident[EI_MAG0] == ELFMAG0 &&
                ehdr->e_ident[EI_MAG1] == ELFMAG1 &&
                ehdr->e_ident[EI_MAG2] == ELFMAG2 &&
                ehdr->e_ident[EI_MAG3] == ELFMAG3) {
                return 1;
        }
        return 0;
}
int readelf(u_char *binary, int size){
	Elf32_Ehdr *ehdr = (Elf32_Ehdr *)binary;
	if (size < 4 || !is_elf_format(binary)) {
        printf("not a standard elf format\n");
        return 0;
    }
	char ident = ehdr -> e_ident[5];
	if(ident == 1){  //小端
		Elf32_Phdr *phdr = NULL;
		const void *ph_table = ehdr->e_phoff+binary;
		Elf32_Half ph_entry_count = ehdr->e_phnum;
		Elf32_Half ph_entry_size = ehdr->e_phentsize;
		
		for(int i=0;i<ph_entry_count;i++){
			phdr = (Elf32_Phdr*)((const void *)ph_table+i*ph_entry_size);
			printf("%d:0x%x,0x%x\n",i,phdr->p_filesz,phdr->p_memsz);
		}
	}else{ //大端
		Elf32_Shdr *shdr = NULL;
		const void *sh_table = r_32(ehdr->e_shoff)+binary;
		Elf32_Half sh_entry_count = r_16(ehdr->e_shnum); //注意是这是半个字(Half),需要用r_16来翻转
		Elf32_Half sh_entry_size = r_16(ehdr->e_shentsize);
		for(int i=0;i<sh_entry_count;i++){
			shdr = (Elf32_Shdr *)(sh_table+sh_entry_size*i);
			printf("%d:0x%x\n",i,r_32(shdr->sh_addr));
		}
	}
	return 0;
}
```
## Lab 1-2
### Exam
我们已经补全了print的代码，现在有俩结构体：
```c
struct s1 {
	int a;
	char b;
	char c;
	int d;
};

struct s2 {
	int size;
	int c[c_size];
};
```
说明：
1. `struct s2`里，`c_size`保证和`size`相等
2. 给`printf`传入的相关参数是`struct`的**地址**
`printf("%$1T", addr_of_s1)`，输出第一个结构体中的内容，格式如`{1,"a","b",2}`
`printf("%$2T", addr_of_s2)`，输出第二个结构体中的内容，格式如 `{4,3,1,2,4}`。第一个数是 size，之后的是数组 c 里的内容

---
解答：
- `struct s2` 中有一个柔性数组，需要通过 `int c[]` 来定义，或者弄个大数保证 size 一定小于这个数
- 如果用的是 `print_str` 函数 `char *tmp="sss"`，这里一定要用双引号，或者直接 `print_str(out, data, ",", 1, 0);`，因为参数类型是 `char *`。如果用的是 `print_char` 参数类型中是 char，所以需要单引号
- 别忘了每个输出的 `int` 型都需要判断是否为负，需要注意 `neg_flag` 清零问题
代码（仅新增部分）
```c
struct s1{
    int a;
    char b;
    char c;
    int d;
};

struct s2{
    int size;
    int c[]; //柔性数组
};

//void vprintfmt中
   int type;
   
//for循环里
	type = 0;
	if(*fmt=='$'){
    	fmt++;
		if(*fmt=='1'){
			type = 1;
		}else if(*fmt=='2'){
			type = 2;
		}
		fmt++;
	}
	
//switch中
	case 'T':
        if(type==1){
            struct s1 *st1 = (struct s1 *)va_arg(ap, struct s1 *);
            print_str(out, data, "{", 1, 0);
            neg_flag = 0;
            int a = st1->a;
            if(st1->a<0){
                neg_flag = 1;
                a = -a;
            }
            print_num(out, data, a, 10, neg_flag, width, ladjust, padc, 0);
            print_str(out, data, ",", 1, 0);
            print_char(out, data, st1->b, width, ladjust);
            print_str(out, data, ",", 1, 0);
            print_char(out, data, st1->c, width, ladjust);
            print_str(out, data, ",", 1, 0);
            neg_flag = 0;
            int d = st1->d;
            if(d<0){
                neg_flag = 1;
                d = -d;
            }
            print_num(out, data, d, 10, neg_flag, width, ladjust, padc, 0);
            print_str(out, data, "}", 1, 0);
        }else if(type==2){
            struct s2 *st2 = (struct s2 *)va_arg(ap, struct s2 *);
            print_str(out, data, "{", 1, 0);
            int size = st2->size;
            print_num(out, data, size, 10, neg_flag, width, ladjust, padc, 0);
            for (int i = 0; i < size;i++){
                print_str(out, data, ",", 1, 0);
                neg_flag = 0;
                int tmp = st2->c[i];
                if(tmp<0){
                    neg_flag = 1;
                    tmp = -tmp;
                }
                print_num(out, data, tmp, 10, neg_flag, width, ladjust, padc, 0);
            }
            print_str(out, data, "}", 1, 0);
        }
        break;
```
### Extra（暂无）

# 2022
## Lab 1-1
### Exam
输出第二个节和第三个节的文件偏移量和虚拟地址

---
关键代码
```c
for(int i=0;i<sh_entry_count;i++){
	Elf32_Shdr *shdr=(Elf32_Shdr *)((const void *)sh_table+i*sh_entry_size);
	if(i==2 | i==3){
		printf("Read : %d:0x%x,0x%x\n",i,shdr->sh_offset,shdr->sh_addr);
	}
}
```
### Extra
页面大小为 $2^{12}$，检查程序头表，（相邻）两个段再虚拟地址空间上是否有物理重叠（即后一个段的起点在前一个段的终点之前）如果有则报 Conflict，并输出其页面起始地址；如果两个段落在了同一页中，则输出 Overlay，并输出重叠的页面起始地址，并终止检查。最后输出每个段的文件大小和内存大小
疑问：如果同时 Conflict 和 Overlay 的话输出先后有要求吗??

---
思路：`ROUNDDOWN(addr, align)` 的功能是：将地址 `addr` 向下对齐到 `align` 的整数倍。简单来说，就是找到包含这个地址的页面起始地址
`#define ROUNDDOWN(a, n) (((unsigned long)(a)) & ~((n) - 1))`
在标准的 ELF 文件生成过程中，链接器（Linker）会按照虚拟地址（$p\_vaddr$）**从小到大**对程序头表（Program Header Table）进行排序--->因此只需要检测相邻的即可
```c
#define align (1LL << 12)
Elf32_Phdr *phdr1=NULL,*phdr2=NULL,*phdr3=NULL;
for(int i=1;i<ph_entry_count;i++){
	phdr1 = (Elf32_Phdr *)(ph_table+(i-1)*ph_entry_size);
	phdr2 = (Elf32_Phdr *)(ph_table+i*ph_entry_size);
	unsigned long r1 = phdr1->p_vaddr+phdr1->p_memsz;
	unsigned long l2 = phdr2->p_vaddr;
	if(l2<r1){
		printf("Conflict at page va : 0x%x\n",ROUNDDOWN(l2,align));
	}
	if(ROUNDDOWN(r1,align)==ROUNDDOWN(l2,align)){
		printf("Overlay at page va : 0x%x\n",ROUNDDOWN(l2,align));
		return 0;
	}
}
```
## Lab 1-2
### Exam
定义结构体为
```c
struct my_struct{
	int size;
	char c;
	int array[];
}
```
当读取到 `%T` 时，按格式输出 `{size,c,数组中的内容}`，保证 size 和 array 的长度一致，同时也需要可以接受 `width`、`ladjust`、`padc` 信息并且所有输出都保持上述参数一致

---
与 21 年相似

### Extra （C 语言调用汇编函数）
感觉考的概率不大
1. 写 `Makefile` 文件使其能编译 `my_cal.c` 和 `my_driver.S`
2. 在`my_driver.S`中写汇编函数
    `_my_getchar()`能够在标准输入获得一个字符
    `_my_putchar(char)`能够输出所给字符
    `_my_exit()`能够退出函数
3. 在`my_cal.c`中调用第 2 步所写的汇编函数，写一个十进制转二进制的程序。
    程序中不能出现`printf()`函数，评测时会检查，否则爆零。

---
Makefile
```Makefile
all:my_driver.S, my_cal.c
	gcc -c my_driver.S -I../include -o my_driver.o
	gcc -c my_cal.c -o my_cal.o
```
`my_driver.S` (By hjc-owo) + AI 注释
```asm
#include <asm/regdef.h>
#include <asm/cp0regdef.h>
#include <asm/asm.h>

.text

LEAF(_my_getchar) /*LEAF is defined in asm.h and LEAF functions don't call other functions*/
	
	loop_begin:
		li s1, 0xb0000000 // 加载硬件控制器的基地址到 s1。0xb0000000 是常见的仿真器 I/O 地址。
		lb t1, 0x00(s1) //从基地址偏移 0 的位置读取一个字节（8位）到 t1
		beq t1, zero, loop_begin// 如果读到的值等于 0（表示硬件缓冲区目前没数据），跳回 loop_begin 继续等。
		nop // 分支延迟槽：在 MIPS 中，beq 后的指令无论是否跳转都会执行。这里放空指令安全。
		
	sb t1, 0x00(s1) // 将读到的 t1 写回原地址
	move v0, t1 // 将读到的字符移动到 v0 寄存器
	jr ra // 跳转回返回地址（ra），函数结束
	sb zero, 0x10(s1) // 【延迟槽执行】在返回的同时，将 0 写入偏移 0x10 的位置。这通常是“状态复位”或“停止中断”的操作
	
END(_my_getchar)            /*the function defined in asm.h*/

LEAF(_my_putchar)

	li s1, 0xb0000000  // 同样加载 I/O 基地址。
	sb a0, 0x00(s1)  // 将寄存器 a0 中的值（传给函数的第一个参数）写入数据寄存器
	jr ra  // 跳转返回
	sb zero, 0x10(s1) // 【延迟槽执行】写入偏移 0x10 的位置
	
END(_my_putchar)

LEAF(_my_exit)

	li s1, 0xb0000000
	sb zero, 0x10(s1) // 写入 0 到 0x10 偏移量。在仿真器中，这通常被硬编码为“关机”或“停止运行”指令
	
END(_my_exit)
```
`my_calc.c`
```c
#include <my_driver.S>

char a[1086],b[1086];
int ans,i,j;
int n=1;
char x;

int main(){
	while((x=_my_getchar())!='\n'){
		a[i++]=x-'0';
	}
	for(j=i-1;j>=0;j--){
		ans+=a[j]*n;
		n*=10;
	}
	for(i=0;ans!=0;i++){
		b[i]=ans%2+'0';
		ans /=2;
	}
	for(j=i-1;j>=0;j--){
		_my_putchar(b[j]);
	}
}
```
# 2023
## Exam
`%R` 按下面的格式输出 `(a,b)` 其中 a 和 b 是读入的参数（可能是 long 型，可能是负数）

---
```c
case 'R':
	long num1 = 0, num2 = 0;
	print_char(out, data, '(', 1, 0);
	if(long_flag==1){
		num1 = (long)va_arg(ap, long int);
		num2 = (long)va_arg(ap, long int);
	}else{
		num1 = (long)va_arg(ap, int);
		num2 = (long)va_arg(ap, int);
	}
	neg_flag = 0;
	if(num1<0){
		neg_flag = 1;
		num1 = -num1;
	}
	print_num(out, data, num1, 10, neg_flag, width, ladjust, padc, 0);
	print_char(out, data, ',', 1, 0);
	neg_flag = 0;
	if (num2 < 0)
	{
		neg_flag = 1;
		num2 = -num2;
	}
	print_num(out, data, num2, 10, neg_flag, width, ladjust, padc, 0);
	print_char(out, data, ')', 1, 0);
	break;
```
## Extra
模仿 `kern/printk` 函数的实现，来完成函数 `sprintf`，这个函数需要解析 `fmt` 的格式串，将原本该输出的结果不放在 `stdout` 的标准输出中，而是直接覆盖输出到 `buf` 字符串指针中，返回 `buf` 长度（不包括 `\0`）

---
![[Lab1往年题-1.png]]
这里的 `outputk` 是专门调用硬件函数 `printchar` 来使得可以输出到 `stdout`，因此我们需要修改这个 `outputk` 函数使得其输出到 `buf` 中，注意新函数不能和 `outputk` 同名，编译的时候会报错
对原始 `outputk` 的理解
```c
void outputk(void *data, const char *buf, size_t len) { 
	for (int i = 0; i < len; i++) {
		printcharc(buf[i]); 
	}
}
```
- **`data`**：一个通用指针，用于向输出函数传递额外的上下文信息。在本实现中，它并未被使用（`printk` 调用时传入了 `NULL`），但在其他场景下可以指向一个结构体，用于指定输出目标或状态。
- **`buf`**：指向要输出的字符缓冲区的指针，即需要打印的字符串数据。
- **`len`**：缓冲区中字符的个数，即要输出多少字节。
`void vprintfmt(fmt_callback_t out, void *data, const char *fmt, va_list ap)`，这里的 `data` 是通用指针，和上面的 data 定义一样。`vprintfmt` 会根据 fmt 和 ap 的解析把输出内容传到 `outputk` 的 `buf` 参数中

```c
#include <types.h>
#include <print.h>
#include <string.h> //在lib中有提供这个库

void outputknew(void *data,const char *buf, size_t len){
	for(int i=0;i<len;i++){
		(*data)=buf[i]; //或者((char *)data)[i]=buf[i];
		data++;
	}
}

void sprintf(const char *fmt,...){
	va_list ap;
	va_start(ap,fmt);
	char *ptr=buf;
	vprintfmt(outputknew,&ptr,fmt,ap);  //如果只传入ptr只修改了形参无法真正修改外部的值
	*ptr='\0'; //别忘了最后有\0
	va_end(ap);
	return strlen(ptr); //或者ptr-buf 
}
```
注意 `void *` 类型不能通过 `data[i]` 来访问
关于指针副本：在 `sprintf` 的实现中，需要用一个临时指针（如 `ptr`）来追踪当前写入位置，并将它的地址传递给 `vprintfmt`，而不能直接使用 `buf` 作为写入指针。主要原因如下：

---
1. C 语言的参数传递是值传递
- 当函数接受一个指针参数时，它得到的是该指针的**副本**。函数内部修改这个副本（如 `data++`）不会影响外部的原始指针变量。
- 如果直接传 `buf` 给 `vprintfmt` 及其回调，那么 `outputknew` 在写入字符时，只能对 `buf` 的副本进行移动，而外部的 `buf` 始终指向缓冲区开头。结果就是每次输出都从开头覆盖，无法追加。
2. 需要跟踪写入进度
- 格式化输出时，数据是逐段产生的（如先输出普通文本，再输出数字，等等）。每次回调 `outputknew` 都应当把新的字符**追加**到之前内容之后，而不是从头写起。
- 因此需要一个**可变的指针变量**来记录“下一次写入的位置”。这个指针必须被回调函数**修改**，这样每次写入后位置才能向前推进。
 3. 直接使用 `buf` 无法满足要求
- `buf` 是缓冲区首地址，通常作为常量指针（指向固定地址）。即使把它传给回调，回调也只能拿到一个副本，无法让外部的 `buf` 改变指向。
- 另外，如果试图通过 `&buf` 传递二级指针，那么回调需要以 `char **` 的方式操作，但回调设计为 `void *data`，它必须知道该解释为 `char **`，这要求回调的实现是配合二级指针的（如 `(*(char **)data)++ = ...`）
 4. 新建一个指针副本 `ptr` 解决了这个问题
- 在 `sprintf` 中定义 `char *ptr = buf;`，`ptr` 是一个可以移动的指针。
- 将 `&ptr`（即指针的地址）传给 `vprintfmt`，回调通过 `data` 接收到 `char **`，就可以修改外部的 `ptr`。
- 每次回调写入时，通过类似 `(*(char **)data)++ = ch` 的操作，既写入字符，又让外部的 `ptr` 前进到下一个位置。
- 格式化结束后，`ptr` 正好指向最后一个字符的下一个位置，此时可以安全地添加 `'\0'`，并且 `ptr - buf` 就是写入的字符总数。
# 2024
## Exam
`%P`：按照如下格式输出 `(x, y, |x ^ 2 - y ^ 2|)`

---
```c
case 'P':
	if(long_flag){
		x=va_arg(ap,long int);
		y=va_arg(ap,long int);
	}else{
		x=va_arg(ap,int);
		y=va_arg(ap,int);
	}
	neg_flag=0;
	if(x<0){
		x=-x;
		neg_flag=1;
	}
	print_char(out,data,'(',1,0);
	print_num(out,data,x,10,neg_flag,width,ladjust,padc,0);
	print_str(out,data,", ",2,0);
	neg_flag=0; //一定别忘了重置
	if(y<0){
		y=-y;
		neg_flag=1;
	}
	print_num(out,data,y,10,neg_flag,width,ladjust,padc,0);
	print_str(out,data,", ",2,0);
	long int z=(x+y)*(x-y);
	if(z<0){
		z=-z;
	}
	neg_flag=0;
	print_num(out,data,z,10,neg_flag,width,ladjust,padc,0);
	print_char(out,data,')',1,0);
	break;
```
## Extra
按步骤提示实现 `vscanfmt`
```c
\\ /kern/printk.c
void inputk(void *data, char *buf, size_t len) {
	for (int i = 0; i < len; i++) {
		while ((buf[i] = scancharc()) == '\0') {
		}
		if (buf[i] == '\r') {
			buf[i] = '\n';
		}
	}
}

int scanf(const char *fmt, ...) {
	// Lab 1-Extra: Your code here. (1/5)
	
}

\\ /lib/print.c
int vscanfmt(scan_callback_t in, void *data, const char *fmt, va_list ap) {
	int *ip; 
	char *cp;
	char ch; 
	int base, num, neg, ret = 0; 
	int reg=0; 

	while (*fmt) {
		if (*fmt == '%') {
			ret++;
			fmt++; // 跳过 '%'
			do {
				in(data, &ch, 1);
			} while (ch == ' ' || ch == '\t' || ch == '\n'); // 跳过空白符
			// 注意，此时 ch 为第一个有效输入字符
			switch (*fmt) {
			case 'd': // 十进制
				// Lab 1-Extra: Your code here. (2/5)
				
			case 'x': // 十六进制
				// Lab 1-Extra: Your code here. (3/5)
				
			case 'c':
				// Lab 1-Extra: Your code here. (4/5)
				
			case 's':
				// Lab 1-Extra: Your code here. (5/5)
				
			}
			fmt++;
		}
	}
	return ret;
}
```
---
```c
\\ /kern/printk.c
void inputk(void *data, char *buf, size_t len) {
	for (int i = 0; i < len; i++) {
		while ((buf[i] = scancharc()) == '\0') {
		}
		if (buf[i] == '\r') {
			buf[i] = '\n';
		}
	}
}

int scanf(const char *fmt, ...) {
	// Lab 1-Extra: Your code here. (1/5)
	//照抄printk
	va_list ap;
	va_start(ap, fmt);
	int result = vscanfmt(inputk, NULL, fmt, ap);
	va_end(ap);
	return result;
}

\\ /lib/print.c
int vscanfmt(scan_callback_t in, void *data, const char *fmt, va_list ap) {
	int *ip; //存入的地址
	char *cp;
	char ch; //通过ch读入，in(data,&ch,1);
	int base, num, neg, ret = 0; //base是进制，num是用来处理数字，neg是负数标志，ret是输入变量的个数
	int reg=0;  //用于处理16进制

	while (*fmt) {
		if (*fmt == '%') {
			ret++;
			fmt++; // 跳过 '%'
			do {
				in(data, &ch, 1);
			} while (ch == ' ' || ch == '\t' || ch == '\n'); // 跳过空白符
			// 注意，此时 ch 为第一个有效输入字符
			switch (*fmt) {
			case 'd': // 十进制
				// Lab 1-Extra: Your code here. (2/5)
				neg = 0;
				if (ch == '-')
				{
					neg = 1;
					in(data, &ch, 1);
				}
				base = 10;
				num = 0;
				while(ch>='0' && ch<='9')
				{
					num = num * base;
					num = num + (ch -'0');
					in(data, &ch, 1);
				}
				ip = va_arg(ap, int*);
				if(neg == 1)
					num = -num;
				*ip = num;
				break;
			case 'x': // 十六进制
				// Lab 1-Extra: Your code here. (3/5)
				neg = 0;
				if (ch == '-' )
				{
					neg = 1;
					in(data, &ch, 1);
				}
				base = 16;
				num=0;
				while (ch>='0'&&ch<='9'||ch>='a'&&ch<='f') {
					if (ch>='a')
					{
						reg = ch-'a';
						reg+=10;
					}
					else {
						reg = ch-'0';
					}
					num=num*base;
					num=num+reg;
					in(data,&ch,1);
				}
				if (neg == 1)
					num=-num;
				ip = va_arg(ap,int*);
				*ip = num;
				break;
			case 'c':
				// Lab 1-Extra: Your code here. (4/5)
				cp = va_arg(ap,char*);
				*cp = ch;
				break;
			case 's':
				// Lab 1-Extra: Your code here. (5/5)
				cp = va_arg(ap,char*);
				num = 0;
				while(ch!='\0'&&ch!='\t'&&ch!='\n'&&ch!=' ') {
					cp[num]=ch;
					in(data,&ch,1);
					num++;		
				}
				cp[num]='\0';
				break;
			}
			fmt++;
		}
	}
	return ret;
}
```
# 2025
## Exam
本题要求修改 `lib/print.c` 中的 `vprintfmt` 函数，以及可能需要修改的其他函数，实现对格式化说明符 `k` 的支持，使得 `printk` 可以以“键值对”的形式输出。同时，修改后的代码也应当满足课下任务中所要求的 `printk` 格式。即 `%[flags][width][length]specifier` 。
`%[flags][width][length]k` 的格式化行为如下：读取两个变长参数 `key` 和 `value`，输出 `<key> => <value>`，其中，`=>` 及其两边的空格为固定内容，`<key>` 表示参数 `key` 的格式化结果，`<value>` 同理。
（1） `key` 为一个字符串，按照 `%[flags][width]s` 的方式进行格式化。
（2） `value` 为一个整数，格式化结果应为其在 `%[flags][width][length]d` 下的格式化结果。当 `[length]` 部分为 `l` 时，`<value>` 的类型为 `long int`；否则，`<value>` 的类型为 `int`。

---
```c
case 'k':
	s = (char *)va_arg(ap, char*);
	print_str(out, data, s,width,ladjust);
	char* string=" => ";
	print_str(out, data,string,4,0);
	if(long_flag)
		num = va_arg(ap, long int);
	else
		num = va_arg(ap, int);
	neg_flag=0;
	if(num<0){
		num=-num;
		neg_flag=1;
	}
	print_num(out,data,num,10,neg_flag,width,ladjust,padc,0);
	break;
```
## Extra
要求完成一个 `fprintf()` 类似的函数，能够向缓冲区里边写东西（往一个结构体所维护的（文件）字符串里边写东西）
文件表示方法
```c
typedef struct {
    char * base;
    char * ptr;
    char * end;
} FILE;
```
-  `void outputf(void *data, const char *buf, size_t len);`
类似于 `outputk()` ，但这里的 `*data` 就是要写入的文件指针，然后从 `buf` 里边写东西到 `data` 维护的文件里即可
-  `FILE *fmemopen(FILE *stream, void *buf, const char *mode);`
打开文件，并通过设置的 `mode` 进行初始化文件结构体
模式包括 `w` 覆盖写和 `a` 追加写
对于 `w` 覆盖写，需要初始化所有的指针为 `buf`
对于 `a` 追加写，`base` 初始化为 `buf`，其余两个初始化为 `buf` 的第一个 `\0`，可以通过 `(char *)(buf) + strlen(buf)` 实现
注意这里的 `"a"` 和 `"w"` 是字符串
当不为这两个模式的时候，返回 `NULL`
- `int fmemprintf(FILE *stream, const char *fmt, ...);`
与课下的 `printk()` 中的 `printk()` 类似，只是需要输出到 `stream` 空间中，所以可以直接调用写好了的 `vprintfmt` 辅助实现，最后需要返回写入了多少个字节
- `int fseek(FILE *stream, long offset, int fromwhere);`
定义了三个宏
```c
 #define SEEK_SET 0
 #define SEEK_CUR 1
 #define SEEK_END 2
```
给出 SEEK 指标（`fromwhere`）以及 `offset` ，更新 `stream` 对应的结构体文件中当且书写位置指针的位置，如果移动之后仍然在文件内，则返回 `0`，否则返回 `-1` 并且不更改指针
-  `int fclose(FILE *stream);`
关闭已经打开的文件，在文件的最后 `end` 处填上 `\0` 即可
固定返回 `0`

---
- `strcmp` 函数如果相等会返回 0
```c
void outputf(void *data,const char *buf,size_t len){
	File *f=(File *)data;
	for(int i=0;i<len;i++){
		*(f->ptr)=buf[i];
		(f->ptr)++;
	}
	if(f->end < f->ptr)
		f->end=f->ptr;
}
```
```c
FILE *fmemopen(FILE *stream, void *buf, const char *mode){
	if(strcmp(mode,"w")==0){
		stream->ptr=(char *)buf;
		stream->base=(char *)buf;
		stream->end=(char *)buf;
		return stream;
	}else if(strcmp(mode, "a")==0){
		stream->ptr=(char *)buf;
		int len=strlen((char *)buf);
		stream->ptr=(char *)buf+len;
		stream->end=(char *)buf+len;
		return stream;
	}
	return NULL;
}
```
```c
int fmemprintf(FILE *stream, const char *fmt, ...){
	char *begin=stream->ptr;
	va_list ap;
	va_start(ap,fmt);
	vprintfmt(outputf,stream,fmt,ap);
	va_end(ap);
	return (int)((stream->ptr)-begin);
}
```
```c
int fseek(FILE *stream, long offset, int fromwhere) {
 	char * a = NULL;
 	if(fromwhere == SEEK_SET) {
 		a = (stream -> base) + offset;
 	} else if(fromwhere == SEEK_CUR) {
 		a = (stream -> ptr) + offset;
 	} else if(fromwhere == SEEK_END) {
 		a = (stream -> end) + offset;
 	} else return -1;
 	if((stream -> base) <= a && a <= (stream -> end)) {
 		stream -> ptr = a;
 		return 0;
 	} else {
 		return -1;
 	}
}
```
```c
int fclose(FILE *stream) {
	*(stream -> end) = '\0';
	return 0;
}
```

---
技巧记录：
- 如果想找某个函数 `grep -R 函数名` -R 的意思是在多个子目录中找