#include "serv.h"
#include "verity_internal.h"

u_int verity_file_block_count(u_int size) {
	return ROUND(size, BLOCK_SIZE) / BLOCK_SIZE;
}

int file_regular(struct File *f) {
	return f && f->f_type == FTYPE_REG;
}

uint32_t verity_hash_update(uint32_t h, const void *data, u_int n) {
	const unsigned char *p = data;

	for (u_int i = 0; i < n; i++) {
		h ^= p[i];
		h *= 16777619u;
	}
	return h;
}

int file_debug_corrupt(char *path, u_int block_index, u_int byte_offset, u_int value) {
	struct File *f;
	u_int block_count;
	u_int diskbno;
	void *blk;
	int r;

	if (path == 0 || path[0] == '\0' || strlen(path) >= MAXPATHLEN) {
		return -E_BAD_PATH;
	}
	if ((r = file_open(path, &f)) < 0) {
		return r;
	}
	if (!file_regular(f) || byte_offset >= BLOCK_SIZE) {
		return -E_INVAL;
	}

	block_count = verity_file_block_count(f->f_size);
	if (block_index >= block_count) {
		return -E_INVAL;
	}
	if ((r = file_map_block(f, block_index, &diskbno, 0)) < 0) {
		return r;
	}
	if ((r = read_block(diskbno, &blk, 0)) < 0) {
		return r;
	}
	((unsigned char *)blk)[byte_offset] = value;
	return dirty_block(diskbno);
}
