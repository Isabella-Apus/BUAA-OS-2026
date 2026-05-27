#ifndef _FS_VERITY_INTERNAL_H_
#define _FS_VERITY_INTERNAL_H_

#include <error.h>
#include <fsreq.h>

uint32_t verity_hash_update(uint32_t h, const void *data, u_int n);
u_int verity_file_block_count(u_int size);
int file_regular(struct File *f);
int file_seal(char *path);
int file_verify(struct File *f);
int file_debug_corrupt(char *path, u_int block_index, u_int byte_offset, u_int value);
void free_block(u_int);
int dirty_block(u_int);
void write_block(u_int);
void *disk_addr(u_int blockno);
int read_block(u_int blockno, void **blk, u_int *isnew);
int file_map_block(struct File *f, u_int filebno, u_int *diskbno, u_int alloc);
void serve_seal(u_int envid, struct Fsreq_path *rq);
void serve_verify(u_int envid, struct Fsreq_path *rq);
void serve_debug_corrupt(u_int envid, struct Fsreq_debug_corrupt *rq);

#endif
