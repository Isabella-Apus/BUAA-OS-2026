```C
/* Super */  
struct Super {  
        uint32_t s_magic;   // 魔数, 为一个常量 = FS_MAGIC  
        uint32_t s_nblocks; // 记录本文件系统有多少个磁盘块, 该文件系统 1024 块  
        struct File s_root; // 根目录, 其 f_type 为 FTYPE_DIR, f_name 为 '/'  
};  
​  
/* File */  
struct File {  
        char f_name[MAXNAMELEN]; // 文件名称, 文件名最长为 MAXNAMELEN = 128  
        uint32_t f_size;         // 文件大小(字节)  
        uint32_t f_type;         // 文件类型, 普通文件(FTYPR_REG)和目录(FTYPE_DIR)  
        uint32_t f_direct[NDIRECT]; // 文件的直接指针, 每个文件控制块设有 10 个直接指针, 记录文件的数据块在磁盘上的位置  
        uint32_t f_indirect; // 文件过大时, 用来指向一个间接磁盘块, 用来存储指向文件内容的磁盘块的指针  
​  
        struct File *f_dir; // 指向文件所属的文件目录  
        char f_pad[FILE_STRUCT_SIZE - MAXNAMELEN - (3 + NDIRECT) * 4 - sizeof(void *)]; // 让整数个文件结构体占用一个磁盘块, 填充结构体中剩下的字节  
} __attribute__((aligned(4), packed));  
​  
/* Block ./tools/fsformat.c */  
struct Block {  
    uint8_t data[BLOCK_SIZE];  
    uint32_t type;  
} disk[NBLOCK];
```
## 整体调用关系
```text  
用户程序  
↓  
open / read / write / close / remove / sync  
↓  
user/lib/file.c + user/lib/fd.c  
↓  
user/lib/fsipc.c  
↓  
IPC  
↓  
fs/serv.c  
↓  
fs/fs.c  
↓  
fs/ide.c  
```
## 一、磁盘读写相关函数  
### 1. `ide_read`  
```c  
void ide_read(u_int diskno, u_int secno, void *dst, u_int nsecs); 
```  
从磁盘读取若干个扇区到内存中。  
参数含义：  
```c  
diskno // 磁盘编号，一般为 0  
secno // 起始扇区号  
dst // 读到哪个内存地址  
nsecs // 读多少个扇区  
```  
常见用法：  
```c  
ide_read(0, blockno * SECT2BLK, va, SECT2BLK);  
```  
意思是：把 `blockno` 对应的磁盘块从磁盘读到 `va` 这个虚拟地址。  
### 2. `ide_write`  
```c  
void ide_write(u_int diskno, u_int secno, void *src, u_int nsecs);  
```  
把内存中的数据写回磁盘。  
常见用法：  
```c  
ide_write(0, blockno * SECT2BLK, va, SECT2BLK);  
```  
意思是：把内存中 `va` 处的一个磁盘块写回磁盘的 `blockno` 位置。
## 二、块缓存相关函数  
文件系统服务进程会把磁盘块映射到自己的虚拟地址空间中。  
核心思想是：  
```c  
磁盘块 blockno <==> 虚拟地址 DISKMAP + blockno * BLOCK_SIZE  
```  
### 1. `diskaddr`  
```c  
void *diskaddr(u_int blockno);  
```  
根据磁盘块号计算这个块在文件系统服务进程中的虚拟地址。  
常见用法：  
```c  
void *va = diskaddr(blockno);  
```  
比如 `blockno = 5`，它会返回第 5 个磁盘块对应的缓存虚拟地址。  
### 2. `block_is_mapped`  
```c  
void *block_is_mapped(u_int blockno);  
```  
判断某个磁盘块是否已经被映射到内存中。  
如果已经映射，返回它的虚拟地址；如果还没映射，返回 `NULL`。  
常见用法：  
```c  
void *va = block_is_mapped(blockno);  
if (va == NULL) {  
map_block(blockno);  
}  
```  
### 3. `map_block`  
```c  
int map_block(u_int blockno);  
```  
给某个磁盘块分配一页物理内存，并把它映射到 `diskaddr(blockno)` 这个虚拟地址上。  
注意：  
`map_block` 只是建立内存映射，不一定会从磁盘读内容。真正读磁盘一般由 `read_block` 完成。  
常见用法：  
```c  
if ((r = map_block(blockno)) < 0) {  
return r;  
}  
```  
### 4. `read_block`  
```c  
int read_block(u_int blockno, void **blk, u_int *isnew);  
```  
把指定磁盘块读入内存，并通过 `blk` 返回这个块的虚拟地址。  
常见流程：  
```text  
检查 blockno 是否合法  
↓  
检查该块是否已经映射  
↓  
没映射就 map_block  
↓  
调用 ide_read 从磁盘读入  
↓  
通过 blk 返回虚拟地址  
```  
常见用法：  
```c  
void *blk;  
  
if ((r = read_block(1, &blk, 0)) < 0) {  
return r;  
}  
```  
### 5. `write_block`  
```c  
void write_block(u_int blockno);  
```  
把内存中某个块缓存写回磁盘。  
常见用法： 
```c  
write_block(blockno);  
```  
常见场景：  
```text  
文件内容被修改  
↓  
缓存页变 dirty  
↓  
关闭文件或 sync  
↓  
write_block 写回磁盘  
```  
### 6. `alloc_block`  
```c  
int alloc_block(void);  
```  
申请一个新的磁盘块。  
它一般会：  
```text  
从 bitmap 中找空闲块  
↓  
标记为已使用  
↓  
map_block 映射到内存  
↓  
返回 blockno  
```  
常见用法：  
```c  
int bno = alloc_block();  
  
if (bno < 0) {  
return bno;  
}  
```  
## 7. `free_block`  
```c  
void free_block(u_int blockno);  
```  
释放一个磁盘块，把它重新标记为空闲。  
常见场景：  
```text  
删除文件  
截断文件  
释放不再使用的数据块  
```  
注意：  
`blockno == 0` 一般不能释放，因为 0 号块是保留块。 
## 三、文件块管理函数  
这一层主要处理：  
```text  
文件内部第几个块 filebno  
↓  
真实磁盘块号 diskbno  
↓  
内存中的块地址 blk  
```
### 1. `file_block_walk`  
```c  
int file_block_walk(struct File *f, u_int filebno, uint32_t **ppdiskbno, u_int alloc);  
```  
找到文件第 `filebno` 个块对应的“磁盘块号存放位置”。  
它的作用不是直接取出文件内容，而是找到保存磁盘块号的那个指针位置。  
如果 `filebno < NDIRECT`：  
```c  
ppdiskbno = &f->f_direct[filebno];  
```  
如果 `filebno >= NDIRECT`，就需要通过 `f_indirect` 找间接块。  
常见用法：  
```c  
uint32_t *pdiskbno; 
if ((r = file_block_walk(f, filebno, &pdiskbno, 1)) < 0) {  
return r;  
}  
```  
可以把它理解成文件系统里的“页表 walk”。  
### 2. `file_map_block`  
```c  
int file_map_block(struct File *f, u_int filebno, u_int *diskbno, u_int alloc);  
```  
把文件内部块号 `filebno` 转换成真实磁盘块号 `diskbno`。  
如果这个文件块还没有分配磁盘块，并且 `alloc == 1`，就会新分配一个磁盘块。  
常见用法：  
```c  
u_int diskbno;  
  
if ((r = file_map_block(f, filebno, &diskbno, 1)) < 0) {  
return r;  
}  
```  
它通常被 `file_get_block` 调用。  
### 3. `file_get_block`  
```c  
int file_get_block(struct File *f, u_int filebno, void **blk);  
```  
获取文件第 `filebno` 个数据块在内存中的地址。  
它的逻辑是：  
```text  
filebno  
↓  
file_map_block 得到 diskbno  
↓  
read_block 把 diskbno 对应块读入内存  
↓  
blk 返回该块的虚拟地址  
```  
常见用法：  
```c  
void *blk;  
  
if ((r = file_get_block(f, filebno, &blk)) < 0) {  
	return r;  
}  
```  
比如在目录中查找文件时，会把目录文件的某个块读出来：  
```c  
if ((r = file_get_block(dir, i, &blk)) < 0) {  
	return r;  
}  
```  
因为目录文件的数据块里存的是很多个 `struct File`。  
### 4. `file_dirty`  
```c  
int file_dirty(struct File *f, u_int offset);  
```  
把文件中 `offset` 所在的数据块标记为 dirty。  
常见场景是写文件后：  
```c  
memcpy(dst, src, n);  
file_dirty(f, offset);  
```  
如果不标记 dirty，文件系统可能不知道这个块被改过，后面就不会写回磁盘。  
### 5. `file_set_size`  
```c  
int file_set_size(struct File *f, u_int newsize);  
```  
修改文件大小。  
常见场景：  
```text  
写文件时文件变大  
ftruncate 改变文件大小  
O_TRUNC 清空文件  
删除文件前截断为 0  
```  
常见用法：  
```c  
file_set_size(f, 0);  
```  
表示把文件大小改成 0。  
### 6. `file_truncate`  
```c  
void file_truncate(struct File *f, u_int newsize);  
```  
把文件截断到指定大小，并释放多余的数据块。  
删除文件时经常会先把文件截断为 0，释放它占用的磁盘块。 
### 7. `file_flush`  
```c  
void file_flush(struct File *f);  
```  
把文件中所有 dirty 的数据块写回磁盘。  
常见用法：  
```c  
file_flush(f);  
```  
常见场景：  
```text  
关闭文件  
同步文件系统  
确保文件内容真正落盘  
```  
### 8. `file_remove`  
```c  
int file_remove(char *path);  
```  
删除指定路径的文件。  
大致流程：  
```text  
walk_path 找到文件  
↓  
file_truncate(f, 0) 释放数据块  
↓  
清空 f_name  
↓  
标记目录块 dirty  
```  
常见用法：  
```c  
file_remove("/test.txt");  
```  
## 四、目录和路径相关函数  
目录本质上也是文件，只是它的数据块里存的是 `struct File` 数组。  
### 1. `dir_lookup`  
```c  
int dir_lookup(struct File *dir, char *name, struct File **file);
```  
在目录 `dir` 下查找名为 `name` 的文件。  
```text  
遍历目录的每个数据块  
↓  
把数据块看作 struct File 数组  
↓  
比较每个 File 的 f_name  
↓  
找到后通过 file 返回  
```  
常见用法：  
```c  
struct File *file;  
  
if ((r = dir_lookup(dir, name, &file)) < 0) {  
return r;  
}  
```  
### 2. `dir_alloc_file`  
```c  
int dir_alloc_file(struct File *dir, struct File **file);  
```  
在目录 `dir` 中申请一个空闲的 `struct File` 项。  
常见场景：  
```text  
创建新文件  
创建新目录项  
```  
它会在目录的数据块中寻找：  
```c  
f->f_name[0] == '\0'  
```  
这样的空闲项。  
常见用法：  
```c  
struct File *f;  
  
if ((r = dir_alloc_file(dir, &f)) < 0) {  
return r;  
}  
```  
### 3. `walk_path`  
```c  
int walk_path(char *path, struct File **pdir, struct File **pfile, char *lastelem);  
```  
从根目录开始解析路径。  
参数含义：  
```c  
pdir // 返回目标文件所在父目录  
pfile // 返回目标文件  
lastelem // 如果目标不存在，返回最后一级名字  
```  
常见用法：  
```c  
struct File *dir;  
struct File *file;  
char name[MAXNAMELEN];  
  
r = walk_path("/a/b/c.txt", &dir, &file, name);  
```  
### 4. `file_open`  
```c  
int file_open(char *path, struct File **file);  
```  
打开一个已经存在的文件。  
它本质上是对 `walk_path` 的封装。  
常见用法：  
```c  
struct File *f;  
  
if ((r = file_open("/hello.txt", &f)) < 0) {  
return r;  
}  
```  
### 5. `file_create`  
```c  
int file_create(char *path, struct File **file);  
```  
创建一个新文件。   
大致流程：  
```text  
walk_path 找父目录  
↓  
dir_alloc_file 分配目录项  
↓  
填写 f_name / f_type / f_size  
```  
常见用法：  
```c  
struct File *f;  
  
if ((r = file_create("/new.txt", &f)) < 0) {  
return r;  
}  
```  
## 五、文件系统服务端函数  
这一层在 `fs/serv.c` 中，负责接收用户进程的 IPC 请求。  
用户程序不会直接调用这些函数，但理解调用链很重要。  
### 1. `serve_open`  
```c  
void serve_open(u_int envid, struct Fsreq_open *rq);  
```  
处理用户的打开文件请求。  
```text  
open_alloc 分配服务端打开文件项  
↓  
file_open 或 file_create  
↓  
填写 Filefd  
↓  
把 Filefd 页映射回用户进程  
```  
对应用户态函数：  
```c  
fsipc_open(path, mode, fd);  
```  
### 2. `serve_map`  
```c  
void serve_map(u_int envid, struct Fsreq_map *rq);  
```  
处理用户的文件数据块映射请求。  
```text  
根据 fileid 找到打开文件  
↓  
根据 offset 找到文件块  
↓  
file_get_block 获取块  
↓  
把该块映射到用户进程  
```  
对应用户态函数：  
```c  
fsipc_map(fileid, offset, dstva);  
```  
### 3. `serve_dirty`  
```c  
void serve_dirty(u_int envid, struct Fsreq_dirty *rq);  
```  
处理用户的 dirty 标记请求。  
写文件时，用户进程修改的是已经映射到自己地址空间中的文件页。  
写完后需要通知文件系统服务：这个文件 offset 对应的块被改过了  
对应用户态函数：  
```c  
fsipc_dirty(fileid, offset);  
```  
### 4. `serve_close`  
```c  
void serve_close(u_int envid, struct Fsreq_close *rq);  
```  
处理关闭文件请求。  
```text  
根据 fileid 找到打开文件  
↓  
file_close  
↓  
file_flush 写回 dirty 块  
↓  
清理打开文件表  
```  
对应用户态函数：  
```c  
fsipc_close(fileid);  
```  
### 5. `serve_remove`  
```c  
void serve_remove(u_int envid, struct Fsreq_remove *rq);  
```  
处理删除文件请求。  
对应调用链：  
```text  
remove  
↓  
fsipc_remove  
↓  
serve_remove  
↓  
file_remove  
```  
### 6. `serve_sync`  
```c  
void serve_sync(u_int envid);  
```  
处理同步文件系统请求。  
对应调用链：  
```text  
sync  
↓  
fsipc_sync  
↓  
serve_sync  
↓  
fs_sync  
```  
## 六、FSIPC 用户态封装函数  
这一层在 `user/lib/fsipc.c` 中。  
它们负责把用户请求包装成 IPC 消息，发给文件系统服务进程。  
### 1. `fsipc`  
```c  
static int fsipc(u_int type, void *fsreq, void *dstva, u_int *perm);  
```  
所有 `fsipc_*` 函数的底层公共函数。  
```text  
向 fs_serv 发送 IPC 请求  
↓  
等待 fs_serv 回复  
↓  
必要时接收映射页  
```  
常见用法：  
```c  
return fsipc(FSREQ_REMOVE, req, 0, 0);  
``` 
### 2. `fsipc_open`  
```c  
int fsipc_open(const char *path, u_int omode, struct Fd *fd);  
```  
请求文件系统服务进程打开文件。  
常见用法：  
```c  
fsipc_open("/hello.txt", O_RDONLY, fd);  
```  
它会让服务端打开文件，并把 `Filefd` 页映射到用户进程中。  
### 3. `fsipc_map`  
```c  
int fsipc_map(u_int fileid, u_int offset, void *dstva);  
```  
请求服务端把文件某个数据块映射到用户空间。  
常见用法：  
```c  
fsipc_map(fileid, offset, dstva);  
```  
`open` 中会循环调用它，把文件内容映射进来。  
### 4. `fsipc_dirty`  
```c  
int fsipc_dirty(u_int fileid, u_int offset);  
```  
通知服务端：文件中 `offset` 所在块已经被修改。  
常见用法：  
```c  
fsipc_dirty(fileid, offset);  
```  
通常在 `file_write` 中使用。  
### 5. `fsipc_set_size`  
```c  
int fsipc_set_size(u_int fileid, u_int size);  
```  
请求服务端修改文件大小。  
常见用法：  
```c  
fsipc_set_size(fileid, newsize);  
```  
通常在 `ftruncate` 或写文件扩展大小时使用。 
### 6. `fsipc_close`  
```c  
int fsipc_close(u_int fileid);  
```  
请求服务端关闭文件。   
常见用法：  
```c  
fsipc_close(fileid);  
```  
###  7. `fsipc_remove`  
```c  
int fsipc_remove(const char *path);  
```  
请求服务端删除文件。  
常见用法：  
```c  
fsipc_remove("/test.txt");  
```  
### 8. `fsipc_sync`  
```c  
int fsipc_sync(void);  
```  
请求服务端同步整个文件系统。  
## 七、用户态文件接口函数  
这一层在 `user/lib/file.c` 中，是用户程序最接近的文件接口。  
### 1. `open`  
```c  
int open(const char *path, int mode);  
```  
打开文件，并返回文件描述符编号。  
大致流程：  
```text  
fd_alloc 分配 fd  
↓  
fsipc_open 请求服务端打开文件  
↓  
fd2data 得到文件数据映射区  
↓  
fsipc_map 映射文件内容  
↓  
fd2num 返回 fd 编号  
```  
### 2. `file_read`  
```c  
static int file_read(struct Fd *fd, void *buf, u_int n, u_int offset);  
```  
从文件中读取数据。  
注意：  
这里的文件内容已经被映射到用户空间，所以读文件本质上是内存复制。  
核心逻辑类似：  
```c  
memcpy(buf, fd2data(fd) + offset, n);  
```  
常见场景：  
```text  
read  
↓  
dev_lookup  
↓  
file_read  
```  
### 3. `file_write`  
```c  
static int file_write(struct Fd *fd, const void *buf, u_int n, u_int offset);  
```  
向文件写入数据。  
核心逻辑类似：  
```c  
memcpy(fd2data(fd) + offset, buf, n);  
fsipc_dirty(fileid, offset);  
```  
如果写入超过原文件大小，还需要先扩展文件大小。  
常见调用链：  
```text  
write  
↓  
file_write  
↓  
必要时 ftruncate  
↓  
memcpy 写入映射区  
↓  
fsipc_dirty 标记 dirty  
```  
### 4. `read_map`  
```c  
int read_map(int fdnum, u_int offset, void **blk);  
```  
获取某个文件偏移对应的映射页地址。  
它不复制文件内容，而是直接返回该页的地址。  
常见用法：  
```c  
void *blk;  
  
if ((r = read_map(fd, 0, &blk)) < 0) {  
return r;  
}  
```  
### 5. `ftruncate`  
```c  
int ftruncate(int fdnum, u_int size);  
```  
修改已经打开文件的大小。  
常见场景：  
```text  
O_TRUNC 打开文件  
写文件导致文件变大  
手动截断文件  
```  
### 6. `remove`  
```c  
int remove(const char *path);  
```  
删除文件。  
它是用户态接口，内部调用：
```c
fsipc_remove(path);
```
### 7. `sync`  
```c  
int sync(void);  
```  
同步文件系统，把 dirty 块写回磁盘。  
内部调用：  
```c  
fsipc_sync();  
```  
## 八、文件描述符相关函数  
这一层在 `user/lib/fd.c` 中。  
它负责管理用户进程中的文件描述符表。 
### 1. `fd_alloc`  
```c  
int fd_alloc(struct Fd **fd);  
```  
分配一个空闲的文件描述符槽位。  
常见用法：  
```c  
struct Fd *fd;  
  
if ((r = fd_alloc(&fd)) < 0) {  
return r;  
}  
```  
`open` 函数最开始就会调用它。  
### 2. `fd_lookup`  
```c  
int fd_lookup(int fdnum, struct Fd **fd);  
```  
根据文件描述符编号找到对应的 `struct Fd *`。  
常见用法：  
```c  
struct Fd *fd;  
  
if ((r = fd_lookup(fdnum, &fd)) < 0) {  
return r;  
}  
```  
`read`、`write`、`close`、`seek` 都会用到它。  
### 3. `fd2data`  
```c  
void *fd2data(struct Fd *fd);  
```  
根据文件描述符地址，计算该 fd 对应的文件数据映射区起始地址。  
常见用法：  
```c  
char *data = fd2data(fd);  
```  
之后读写文件时，本质上就是在这片映射区上做 `memcpy`。  
### 4. `fd2num`  
```c  
int fd2num(struct Fd *fd);  
```  
根据 `struct Fd *` 反推出文件描述符编号。  
常见用法：  
```c  
int fdnum = fd2num(fd);  
```  
`open` 最后通常会用它返回 fd 编号。  
###  5. `read`  
```c  
int read(int fdnum, void *buf, u_int n);  
```  
通用读接口。  
```text  
fd_lookup 找 fd  
↓  
dev_lookup 找设备  
↓  
检查是否允许读  
↓  
调用设备的 dev_read  
↓  
更新 fd_offset  
```  
常见用法：  
```c  
char buf[128];  
  
int nread = read(fd, buf, sizeof(buf));  
```  
###  6. `write`  
```c  
int write(int fdnum, const void *buf, u_int n);  
```  
通用写接口。  
```text  
fd_lookup 找 fd  
↓  
dev_lookup 找设备  
↓  
检查是否允许写  
↓  
调用设备的 dev_write  
↓  
更新 fd_offset  
```  
### 7 . `seek`  
```c  
int seek(int fdnum, u_int offset);  
```  
修改文件当前读写偏移。  
常见用法：  
```c  
seek(fd, 0);  
```  
表示把文件读写位置移动到文件开头。  
之后再 `read` 或 `write`，就会从新的 offset 开始。  
### 8. `close`  
```c  
int close(int fdnum);  
```  
关闭文件描述符。  
```text  
fd_lookup 找 fd  
↓  
dev_lookup 找设备  
↓  
调用设备 close  
↓  
解除 fd 映射  
```  
### 9. `fstat`  
```c  
int fstat(int fdnum, struct Stat *stat);  
```  
获取已经打开文件的状态信息。  
常见用法：  
```c  
struct Stat st;  
  
fstat(fd, &st);  
```  
可以获得文件名、大小、类型等信息。  
###  10. `stat`  
```c  
int stat(const char *path, struct Stat *stat);  
```  
获取指定路径文件的状态信息。  
它通常会：  
```text  
open(path)  
↓  
fstat(fd)  
↓  
close(fd)  
```  
常见用法：  
```c  
struct Stat st;  
  
stat("/hello.txt", &st);  
```  
## 九、最核心的调用链总结  
### 1. 打开文件  
```text  
open  
→ fd_alloc  
→ fsipc_open  
→ serve_open  
→ file_open / file_create  
→ fsipc_map  
→ fd2num  
```  
### 2. 读取文件  
```text  
read  
→ fd_lookup  
→ dev_lookup  
→ file_read  
→ fd2data  
→ memcpy  
```  
### 3. 写入文件  
```text  
write  
→ fd_lookup  
→ dev_lookup  
→ file_write  
→ memcpy  
→ fsipc_dirty  
→ serve_dirty  
→ file_dirty  
```  
### 4. 删除文件  
```text  
remove  
→ fsipc_remove  
→ serve_remove  
→ file_remove  
→ file_truncate  
→ free_block  
```  
### 5. 获取文件某个数据块  
```text  
file_get_block  
→ file_map_block  
→ file_block_walk  
→ alloc_block  
→ read_block  
→ ide_read  
```  
### 6. 同步文件系统  
```text  
sync  
→ fsipc_sync  
→ serve_sync  
→ fs_sync  
→ write_block  
→ ide_write  
```
