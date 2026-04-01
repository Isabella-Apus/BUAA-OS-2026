#ifndef ELF64_MINI_H
#define ELF64_MINI_H

#include <stdint.h>

/* ELF64 相关变量类型定义 */
typedef uint16_t Elf64_Half;
typedef uint32_t Elf64_Word;
typedef int32_t Elf64_Sword;
typedef uint64_t Elf64_Xword;
typedef int64_t Elf64_Sxword;
typedef uint64_t Elf64_Addr;
typedef uint64_t Elf64_Off;
typedef uint16_t Elf64_Section;

/* e_ident 相关索引与关键常量 */
#define EI_NIDENT 16
#define EI_MAG0 0
#define EI_MAG1 1
#define EI_MAG2 2
#define EI_MAG3 3
#define EI_CLASS 4
#define EI_DATA 5

#define ELFMAG0 0x7f
#define ELFMAG1 'E'
#define ELFMAG2 'L'
#define ELFMAG3 'F'

#define ELFCLASS64 2
#define ELFDATA2LSB 1

/* ELF64 文件头 */
typedef struct {
    unsigned char e_ident[EI_NIDENT]; /* ELF 标识信息（含魔数/位宽/字节序等） */
    Elf64_Half e_type;	    /* 目标文件类型（如可执行文件、可重定位文件） */
    Elf64_Half e_machine;   /* 指令集架构（如 x86-64） */
    Elf64_Word e_version;   /* ELF 版本号 */
    Elf64_Addr e_entry;	    /* 程序入口虚拟地址 */
    Elf64_Off e_phoff;	    /* 程序头表在文件中的偏移 */
    Elf64_Off e_shoff;	    /* 节头表在文件中的偏移 */
    Elf64_Word e_flags;	    /* 体系结构相关标志 */
    Elf64_Half e_ehsize;    /* ELF 文件头大小 */
    Elf64_Half e_phentsize; /* 程序头表每项大小 */
    Elf64_Half e_phnum;	    /* 程序头表表项数量 */
    Elf64_Half e_shentsize; /* 节头表每项大小 */
    Elf64_Half e_shnum;	    /* 节头表表项数量 */
    Elf64_Half e_shstrndx;  /* 节名称字符串表对应的节头下标 */
} Elf64_Ehdr;

/* ELF64 节头表表项 */
typedef struct {
    Elf64_Word sh_name;	  /* 节名在节名称字符串表（.shstrtab）中的偏移 */
    Elf64_Word sh_type;	  /* 节类型（如 PROGBITS/SYMTAB/STRTAB） */
    Elf64_Xword sh_flags; /* 节属性标志（可写/可执行等） */
    Elf64_Addr sh_addr;	  /* 节加载到内存后的地址 */
    Elf64_Off sh_offset;  /* 节内容在文件中的偏移 */
    Elf64_Xword sh_size;  /* 节总大小 */
    Elf64_Word sh_link; /* 关联节下标（符号表 .symtab 用它指向符号字符串表） */
    Elf64_Word sh_info; /* 附加信息（依节类型而定） */
    Elf64_Xword sh_addralign; /* 节对齐要求 */
    Elf64_Xword sh_entsize; /* 若该节为表结构，则为每项大小（如 Elf64_Sym（符号表表项）的大小） */
} Elf64_Shdr;

#endif
