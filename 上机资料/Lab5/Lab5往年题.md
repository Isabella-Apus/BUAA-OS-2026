# 2023
## Exam
我们在课下已经实现了函数 int open (const char \*path, int mode) ，利用绝对路径（相对于根目录的路径）path 定位文件。在实际的用户程序中，完成同一任务时打开的多个文件往往存储在同一目录下，然而系统每次打开文件时都需要从根目录开始查找路径，从而重复访问相同的目录。

在本次题中，要求实现 int openat (int dirfd, const char \*path, int mode) 函数，利用相对于目录 dirfd 的相对路径 path 定位并打开文件，其中文件描述符 dirfd 指向已通过 open () 打开的目录。相对路径 path 也可能包含路径分隔符 /，表示查找目录 dirfd 下嵌套的目录中的文件。
### 实现思路 
在 `user/include/fsreq.h` 中增加一个对于文件系统的请求类型 ` #define FSREQ_OPENAT 8 ` 和请求结构体：
```c
struct Fsreq_openat {
  	u_int dir_fileid;
  	char req_path[MAXPATHLEN];
  	u_int req_omode;
};
```
在 `user/lib/fsipc.c` 中仿照 `fsipc_open` 实现 `int fsipc_openat (u_int dir_fileid, const char *path, u_int omode, struct Fd *fd)`，完成对 `Fsreq_openat` 各个字段的赋值，并与文件系统服务进程进行通信。

在 `user/lib/file.c` 中仿照 open 函数实现 `int openat (int dirfd, const char *path, int mode)`，实现这一函数的相关提示：
	调用 `fd_lookup` 利用 `dirfd` 查找 `dirfd` 的文件描述符 `struct Fd *dir`
	将 `struct Fd *dir` 指向的类型转换为`struct Filefd`后获得 `dirfd` 对应的 `fileid`
	调用 `fsipc_openat` 打开文件并完成对指针 `fd` 的赋值。

在 `fs/fs.c` 中，仿照 `walk_path` 实现 `int walk_path_at (struct File *par_dir, char *path, struct File **pdir, struct File **pfile, char *lastelem);`
在 `par_dir` 目录下按相对路径 path 查找文件，并仿照 `file_open` 实现 `int file_openat (struct File *dir, char *path, struct File **file)`调用 `walk_path_at` 函数。

在 `fs/serv.c` 中仿照 `serve_open` 实现 `serve_openat` 函数，并在 `serve` 函数中增加关于 `openat` 请求的判断。
	提示：可以参考以下实现，利用 dir_fileid 查找已经被打开的 dirfd 对应的文件控制块：
```c
struct Open *pOpen;
if ((r = open_lookup (envid, rq->dir_fileid, &pOpen)) < 0) {
	ipc_send (envid, r, 0, 0);
	return;
}
struct File *dir = pOpen->o_file;
```

上述函数中，需要在 `user/include/lib.h` 中增加 `int openat (int dirfd, const char *path, int mode)` 、 `int fsipc_openat (u_int, const char *, u_int, struct Fd *)` 函数声明，在 `fs/serv.h` 中增加 `int file_openat (struct File *dir, char *path, struct File **pfile)` 函数声明。

---
`user/lib/fsipc.c`
```c
int fsipc_open(u_int dir_fileid, const char *path, u_int omode, struct Fd *fd) {
	u_int perm;
	struct Fsreq_openat *req;
	req = (struct Fsreq_openat *)fsipcbuf;
	// The path is too long.
	if (strlen(path) >= MAXPATHLEN) {
		return -E_BAD_PATH;
	}
	req->dir_fileid = dir_fileid;
	strcpy((char *)req->req_path, path);
	req->req_omode = omode;
	return fsipc(FSREQ_OPEN, req, fd, &perm);
}
```
`user/lib/file.c`
```c
int openat(int dirfd, const char* path, int mode){
	int r;
	struct Fd *fd;
	r = fd_alloc(&fd);
	if(r!=0)return r;
	struct Fd *dir;
	r = fd_lookup(dirfd, &dir);
	if(r!=0)return r;
	struct Filefd *dirffd = (struct Filefd *)dir;
	fileid = dirffd->f_fileid;
	r = fsipc_openat(filefd, path, mode, fd);
	if(r!=0)return r;
	char *va;
	struct Filefd *ffd;
	u_int size, fileid;
	/* Exercise 5.9: Your code here. (3/5) */
	va = fd2data(fd);
	ffd = (struct Filefd *)fd;
	fileid = ffd->f_fileid;
	size = ffd->f_file.f_size;
	// Step 4: Map the file content using 'fsipc_map'.
	for (int i = 0; i < size; i += PTMAP) {
		/* Exercise 5.9: Your code here. (4/5) */
		r = fsipc_map(fileid, i, va+i);
		if(r!=0){
			return r;
		}
	}
	// Step 5: Return the number of file descriptor using 'fd2num'.
	/* Exercise 5.9: Your code here. (5/5) */
	return fd2num(fd);
}
```
`fs/fs.c`
```c
int walk_path_at(struct File *par_fir, char *path, struct File **pdir, struct File **pfile, char *lastelem) {
	char *p;
	char name[MAXNAMELEN];
	struct File *dir, *file;
	int r;
	// start at the root.
	path = skip_slash(path);
	file = par_fir;  //修改这个位置
	dir = 0;
	name[0] = 0;
	if (pdir) {
		*pdir = 0;
	}
	*pfile = 0;
	// find the target file by name recursively.
	while (*path != '\0') {
		dir = file;
		p = path;
		while (*path != '/' && *path != '\0') {
			path++;
		}
		if (path - p >= MAXNAMELEN) {
			return -E_BAD_PATH;
		}
		memcpy(name, p, path - p);
		name[path - p] = '\0';
		path = skip_slash(path);
		if (dir->f_type != FTYPE_DIR) {
			return -E_NOT_FOUND;
		}
		if ((r = dir_lookup(dir, name, &file)) < 0) {
			if (r == -E_NOT_FOUND && *path == '\0') {
				if (pdir) {
					*pdir = dir;
				}
				if (lastelem) {
					strcpy(lastelem, name);
				}
				*pfile = 0;
			}
			return r;
		}
	}
	if (pdir) {
		*pdir = dir;
	}
	*pfile = file;
	return 0;
}

int file_openat (struct File *dir, char *path, struct File **file){
	return walk_path_at(dir, path, 0, file, 0);
}
```
`fs/serv.c`
```c
void serve_openat(u_int envid, struct Fsreq_open *rq) {
	struct Open *pOpen;
	int r;
	if ((r = open_lookup (envid, rq->dir_fileid, &pOpen)) < 0) {
		ipc_send (envid, r, 0, 0);
		return;
	}
	struct File *dir = pOpen->o_file;
	
	struct File *f;
	struct Filefd *ff;
	struct Open *o;
	// Find a file id.
	if ((r = open_alloc(&o)) < 0) {
		ipc_send(envid, r, 0, 0);
		return;
	}
	if ((rq->req_omode & O_CREAT) && (r = file_create(rq->req_path, &f)) < 0 &&
	    r != -E_FILE_EXISTS) {
		ipc_send(envid, r, 0, 0);
		return;
	}
	// Open the file.
	if ((r = file_openat(rq->req_path, &f)) < 0) {
		ipc_send(envid, r, 0, 0);
		return;
	}
	// Save the file pointer.
	o->o_file = f;
	// If mode include O_TRUNC, set the file size to 0
	if (rq->req_omode & O_TRUNC) {
		if ((r = file_set_size(f, 0)) < 0) {
			ipc_send(envid, r, 0, 0);
			return;
		}
	}
	// Fill out the Filefd structure
	ff = (struct Filefd *)o->o_ff;
	ff->f_file = *f;
	ff->f_fileid = o->o_fileid;
	o->o_mode = rq->req_omode;
	ff->f_fd.fd_omode = o->o_mode;
	ff->f_fd.fd_dev_id = devfile.dev_id;
	ipc_send(envid, 0, o->o_ff, PTE_D | PTE_LIBRARY);
}
```
# 2024
## Exam
在本次题中，要求实现 `int copy(const char *src_path, const char *dst_path)` 函数，将路径 `src_path` 对应的目录复制到 `dst_path` 指定的新目录中。复制时需要递归复制源目录下的所有内容：如果遇到普通文件，则复制文件内容；如果遇到子目录，则创建对应目录并继续递归复制其中的文件和目录。
### 实现思路
在 `user/include/fsreq.h` 中增加一个文件系统请求类型 `FSREQ_COPY`，并增加对应的请求结构体：
```c
struct Fsreq_copy {	
	char req_src_path[MAXPATHLEN];	
	char req_dst_path[MAXPATHLEN];
};
```

在 `user/lib/fsipc.c` 中实现 `int fsipc_copy(const char *src_path, const char *dst_path)` 函数。该函数首先检查源路径和目标路径是否合法，路径不能为空且长度不能超过 `MAXPATHLEN`。然后将源路径和目标路径分别复制到 `fsipcbuf` 中的请求结构体 `Fsreq_copy` 中，最后调用 `fsipc(FSREQ_COPY, req, 0, 0)` 向文件系统服务进程发送复制请求。

在 `user/lib/file.c` 中实现用户态接口函数：
```c
int copy(const char *src_path, const char *dst_path);
```

该函数作为用户程序调用的接口，直接调用 `fsipc_copy(src_path, dst_path)`，将复制请求转交给文件系统服务进程处理。

在 `fs/fs.c` 中实现目录复制的核心逻辑。首先实现 `copy_file_content(struct File *src, struct File *dst)`，用于复制普通文件内容。该函数根据源文件大小计算需要复制的磁盘块数，依次通过 `file_get_block` 获取源文件和目标文件对应的块，将源文件块内容复制到目标文件块中，并调用 `file_dirty` 标记目标文件块已被修改，最后调用 `file_flush` 写回目标文件。

然后实现 `copy_directory_contents(struct File *src, struct File *dst)`，用于递归复制目录内容。该函数遍历源目录中的每一个文件项：如果文件项为空，则跳过；否则在目标目录中通过 `dir_alloc_file` 分配一个新的文件项，并复制文件名、文件大小、文件类型等元信息。如果该文件项是目录，则递归调用 `copy_directory_contents`；如果是普通文件，则调用 `copy_file_content` 复制文件内容。

在 `fs/fs.c` 中还需要实现 `directory_copy(char *src_path, char *dst_path)`。该函数先通过 `file_open` 打开源路径对应的目录，再通过 `file_create` 创建目标路径对应的新目录，将目标文件类型设置为 `FTYPE_DIR`，最后调用 `copy_directory_contents` 完成整个目录的递归复制。

在 `fs/serv.c` 中实现 `serve_copy` 函数。该函数从请求结构体中取出源路径和目标路径，调用 `directory_copy(rq->req_src_path, rq->req_dst_path)` 执行目录复制。如果复制失败，则通过 `ipc_send` 向用户进程返回错误码；如果复制成功，则返回 `0`。

此外，还需要在文件系统服务进程的请求分发函数中增加对 `FSREQ_COPY` 的处理，使用户程序调用 `copy` 时能够正确进入 `serve_copy`。同时，需要在相关头文件中增加 `copy`、`fsipc_copy`、`directory_copy` 等函数声明。

---
`user/lib/fsipc.c`
```c
int fsipc_copy(const char *src_path, const char *dst_path) {
	// Lab 5-2-Exam: Your code here. (1/6)
	int len;
	struct Fsreq_copy *req = (struct Fsreq_copy *)fsipcbuf;
	len = strlen(src_path);
	if (len == 0 || len > MAXPATHLEN) {
		return -E_BAD_PATH;
	}
	strcpy(req->req_src_path, src_path);
	len = strlen(dst_path);
	if (len == 0 || len > MAXPATHLEN) {
		return -E_BAD_PATH;
	}
	strcpy(req->req_dst_path, dst_path);
	return fsipc(FSREQ_COPY, req, 0, 0);
}
```
`user/lib/file.c`
```c
int copy(const char *src_path,const char *dst_path){
	// Lab 5-2-Exam: Your code here. (2/6)
	return fsipc_copy(src_path, dst_path);
}
```
`fs/fs.c`
```c
int copy_file_content(struct File *src, struct File *dst) {
	void *src_blk, *dst_blk;
	int r;
	int nblock;
	// Calculate the total number of blocks in the source file.
	nblock = ROUND(src->f_size, BLOCK_SIZE) / BLOCK_SIZE;
	for (u_int i = 0; i < nblock; i++) {
		// Lab 5-2-Exam: Your code here. (3/6)
		r = file_get_block(src, i, &src_blk));
		if(r!=0)return r;
		r = file_get_block(dst, i, &dst_blk));
		if(r!=0)return r;
		memcpy(dst_blk, src_blk, BLOCK_SIZE);
		file_dirty(dst, i * BLOCK_SIZE);
	}
	// Flush the changes to the destination file
	file_flush(dst);
	return 0;
}

int copy_directory_contents(struct File *src, struct File *dst) {
	struct File *dir_content;
	void *blk;
	int r;
	// Iterate over each block in the source directory
	for (u_int i = 0; i < ROUND(src->f_size, BLOCK_SIZE) / BLOCK_SIZE; i++) {
		if ((r = file_get_block(src, i, &blk)) < 0) {
			return r;
		}
		dir_content = (struct File *)blk;
		for (int j = 0; j < FILE2BLK; j++) {
			if (dir_content[j].f_name[0] == '\0') continue;
			struct File *dst_file;
			// Step1: Alloc dst_file using 'dir_alloc_file'
			// Lab 5-2-Exam: Your code here. (4/6)
			r = dir_alloc_file(dst, &dst_file));
			if(r!=0)return r;
			// Step2: Assign corresponding values of 'f_name', 'f_dir', 'f_size', 'f_type' to dst_file
			strcpy(dst_file->f_name, dir_content[j].f_name);
			dst_file->f_dir = dst;
			dst_file->f_size = dir_content[j].f_size;
			dst_file->f_type = dir_content[j].f_type;

			// Step3: Invoke either 'copy_directory_contents' or 'copy_file_content',
			// depending on the value of 'f_type'.
			// Lab 5-2-Exam: Your code here. (5/6)
			if (dst_file->f_type == FTYPE_DIR) {
				try(copy_directory_contents(&dir_content[j], dst_file));
			} else if (dst_file->f_type == FTYPE_REG) {
				try(copy_file_content(&dir_content[j], dst_file));
			}
		}
	}
	file_flush(dst);
	return 0;
}

int directory_copy(char *src_path, char *dst_path) {
	struct File *src_dir, *dst_dir;
	int r;
	if ((r = file_open(src_path, &src_dir)) < 0) {
		return r;
	}
	if ((r = file_create(dst_path, &dst_dir)) < 0) {
		return r;
	}
	dst_dir->f_type = FTYPE_DIR;
	return copy_directory_contents(src_dir, dst_dir);
}
```
`fs/serv.c`
```c
void serve_copy(u_int envid, struct Fsreq_copy *rq){
	// Lab 5-2-Exam: Your code here. (6/6)
	int r = directory_copy(rq->req_src_path, rq->req_dst_path);
	if (r < 0) {
		ipc_send(envid, r, 0, 0);
	} else {
		ipc_send(envid, 0, 0, 0);
	}
}
```
# 2025
`fs/fs.c`
```c
int traverse_file(const char *path, struct File *file, const char *name, struct Find_res *res) {
	u_int nblock;
	nblock = file->f_size / BLOCK_SIZE;
	// 1. 检查路径长度是否符合要求，如不符合，直接返回
	if (strlen(path) == 0 || strlen(path) >= MAXPATHLEN) {
		/*返回*/
		return 0;
	}
	// 2. 比较当前文件名是否等于 name，如果相等则更改 res
	if (strcmp(file->f_name, name) == 0) {
		/*增加 res->count*/
		res->count++;
		/*添加 res 的路径*/
		strcpy(res->file_path[res->count-1], path);
	}
	if (file->f_type == FTYPE_DIR) {
		for (int i = 0; i < nblock; i++) {
			void *blk;
			try(file_get_block(file, i ,&blk));
			struct File *files = (struct File *)blk;
			for (struct File *f = files; f < files + FILE2BLK; ++f) {
				char curpath[MAXPATHLEN + MAXNAMELEN + 1];
				// 3. 把 path 和 name 拼接起来得到下一层文件路径，注意结尾的 '\0'
				strcpy(curpath, path);
				int len = strlen(f->f_name);
				if(curpath[strlen(path)-1]!='/'){
					curpath[strlen(path)] = '/';
					strcpy(curpath+strlen(path)+1, f->f_name);
					curpath[strlen(path)+len+1]='\0';
				}else{
					strcpy(curpath+strlen(path), f->f_name);
					curpath[strlen(path)+len]='\0';
				}
				// 提示：我们没有实现 strcat 工具函数，你可以用 strcpy 实现拼接
				// 4. 递归调用 traverse_file 函数
				traverse_file(curpath,f, name, res);
			}
		}
	}
	return 0;
}
int find_files(const char *path, const char *name, struct Find_res *res) {
        struct File *file;
        // 用 walk_path 来找到 path 对应的文件夹
        // Lab5-Exam: Your code here. (1/2)
		if(strlen(path) == 0 || strlen(path)>= MAXPATHLEN){
			return -E_BAD_PATH;
		}
		if(walk_path(path, 0, &file, 0) != 0){
			return -E_NOT_FOUND;
		}
        // 在 path 对应的文件夹下面遍历，找到所有名字为 name 的文件，你可以调用下面的参考函数 traverse_file
        // Lab5-Exam: Your code here. (2/2)
		return traverse_file(path, file, name, res);
}
```