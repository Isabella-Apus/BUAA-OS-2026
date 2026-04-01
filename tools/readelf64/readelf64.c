#include "elf64_mini.h"
#include <stdio.h>
#include <string.h>

/* Overview:
 *   Check whether specified buffer is valid ELF64 data.
 *
 * Pre-Condition:
 *   The memory within [binary, binary+size) must be valid to read.
 *
 * Post-Condition:
 *   Returns 0 if 'binary' isn't an ELF64, otherwise returns 1.
 */
static int is_elf_format(const Elf64_Ehdr *ehdr, size_t size) {
    return ehdr && size >= sizeof(Elf64_Ehdr) && ehdr->e_ident[EI_MAG0] == ELFMAG0 &&
	   ehdr->e_ident[EI_MAG1] == ELFMAG1 && ehdr->e_ident[EI_MAG2] == ELFMAG2 &&
	   ehdr->e_ident[EI_MAG3] == ELFMAG3 && ehdr->e_ident[EI_CLASS] == ELFCLASS64;
}

/* Overview:
 *   Parse ELF64 section headers and print section info.
 *
 * Pre-Condition:
 *   The memory within [binary, binary+size) must be valid to read.
 *
 * Post-Condition:
 *   Return 0 if success. Otherwise return < 0.
 */

int readelf64(const void *binary, size_t size) {
    const Elf64_Ehdr *ehdr = NULL;
    // 设置 ELF64 文件头 ehdr
    // ----- Lab1-Exam: Your code here. (1/5) -----
	ehdr=(Elf64_Ehdr *)binary;

    // 检查文件头 ehdr，判断文件是否为 ELF64 文件
    if (!is_elf_format(ehdr, size)) {
	fputs("not an elf64 file\n", stderr);
	return 0;
    }

    unsigned int section_count;
    // 读取节头总数 section_count
    // ----- Lab1-Exam: Your code here. (2/5) -----
	section_count=ehdr->e_shnum;

    const Elf64_Shdr *sh_table;	 // 节头表
    const Elf64_Shdr *shstrShdr; // 节名称字符串表的节头
    const char *shstrtab;	 // 节名称字符串表的内容字符串

    // 获取节头表地址 sh_table
    sh_table = (const Elf64_Shdr *)((char *)binary + ehdr->e_shoff);

    // 【提示：请大家仔细阅读题面，理解 相关知识说明 中 C. 节名称字符串表 的知识点。】
    // 在下方完成 节名称字符串表的节头 shstrShdr 与 节名称字符串表的内容字符串 shstrtab 的获取。
    // ----- Lab1-Exam: Your code here. (3/5) -----
	shstrShdr =(Elf64_Shdr*)&sh_table[ehdr->e_shstrndx];
	shstrtab=(char *)binary+shstrShdr->sh_offset;

    const char *sectionName; // 提取节名称用的临时变量
    int symtabIndex = -1;    // 记录符号表.symtab的节头在节头表中的索引(下标)
    unsigned int i;
    printf("section_count=%u\n", section_count);

    // 输出每个节信息，并在遇到符号表.symtab时记录下标
    for (i = 0; i < section_count; i++) {
	sectionName = shstrtab + sh_table[i].sh_name;

	int matchSymtab=0;
	// 判断当前节名称是否为 ".symtab"，如果是则matchSymtab为非0，否则为0
	// ----- Lab1-Exam: Your code here. (4/5) -----
	if(strcmp(sectionName,".symtab")==0){
		matchSymtab=1;
			}

	if (matchSymtab) {
	    // 记录符号表.symtab的节头在节头表中的索引(下标)
	    // ----- Lab1-Exam: Your code here. (5/5) -----
		symtabIndex=i;
	}

	// 提示：请在【至少完成 Lab1-Exam: Your code here. (3/5)】后，
	// 取消下方 `printf(...);` 两行的注释，以输出每个节的信息（节名称、sh_offset、sh_size）；
	// 提前取消注释会访问非法内存地址而导致程序崩溃。
	 printf("[%d]\tname=\"%s\"\toffset=0x%lx\tsize=%lu\n", i, sectionName,
	     (unsigned long)sh_table[i].sh_offset, (unsigned long)sh_table[i].sh_size);
    }

    if (symtabIndex < 0) {
	fputs("No .symtab found\n", stderr);
	return 0;
    }

    printf("symtab_index=%d\n", symtabIndex);

    return 0;
}
