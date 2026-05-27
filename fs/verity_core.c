#include "serv.h"
#include "verity_internal.h"

static unsigned char zero_block[BLOCK_SIZE];

static int file_get_existing_block(struct File *f, u_int filebno, void **blk) {
	int r;
	u_int diskbno;

	if ((r = file_map_block(f, filebno, &diskbno, 0)) < 0) {
		return r;
	}

	return read_block(diskbno, blk, 0);
}

// 计算文件当前大小范围内的全文件摘要。
// 未分配的数据块使用 zero_block 作为全 0 块参与计算。
static int file_digest(struct File *f, uint32_t *hash_store) {
	int r;
	uint32_t hash = 0;
	u_int block_count;
	void *blk;

	block_count = verity_file_block_count(f->f_size);
	for (u_int i = 0; i < block_count; i++) {
		u_int n = BLOCK_SIZE;
		if (i == block_count - 1 && f->f_size % BLOCK_SIZE != 0) {
			n = f->f_size % BLOCK_SIZE;
		}

		r = file_get_existing_block(f, i, &blk);
		if (r == -E_NOT_FOUND) {
			hash = verity_hash_update(hash, zero_block, n);
		} else if (r < 0) {
			return r;
		} else {
			hash = verity_hash_update(hash, blk, n);
		}
	}

	*hash_store = hash;
	return 0;
}

// 为路径对应的普通文件建立 verity 数据，并把文件标记为 sealed。
// seal 会记录当前文件大小、计算全文件内容的摘要并保存。
int file_seal(char *path) {
	int r;
	struct File *f;

	if (path == 0 || path[0] == '\0' || strlen(path) >= MAXPATHLEN) {
		return -E_BAD_PATH;
	}
	if ((r = file_open(path, &f)) < 0) {
		return r;
	}
	if (!file_regular(f)) {
		return -E_INVAL;
	}

	// Lab5-Extra: Your code here. (1/6)
	// 调用 file_digest() 计算当前文件的全文件摘要。
	// 然后填写该文件的 FileVerity 结构体，
	// 需要填写的字段有：v_magic、v_flags、v_size 和 v_digest。
	struct FileVerity *fv = file_verity(f);
	if((r = file_digest(f, &(fv->v_digest))) < 0){
		return r;
	}
	fv->v_magic = FVERITY_MAGIC;
	fv->v_flags = FVERITY_SEALED;
	fv->v_size = f->f_size;
	// Lab5-Extra: End (1/6).

	file_close(f);
	if (f->f_dir) {
		file_flush(f->f_dir);
	}
	return 0;
}

// 校验一个已经 sealed 的普通文件。
// 重新计算全文件内容的摘要并与保存的 v_digest 比较，不一致则返回 -E_VERIFY。
int file_verify(struct File *f) {
	struct FileVerity *v;

	if (!file_regular(f) || !file_is_sealed(f)) {
		return -E_INVAL;
	}

	v = file_verity(f);
	if (f->f_size != v->v_size) {
		return -E_VERIFY;
	}

	// Lab5-Extra: Your code here. (2/6)
	// 调用 file_digest() 重新计算摘要，并与 v->v_digest 比较。
	uint32_t digest = 0;
	int r;
	if((r = file_digest(f, &digest))<0){
		return r;
	}
	if(v->v_digest != digest){
		return -E_VERIFY;
	}

	// Lab5-Extra: End (2/6).

	return 0;
}
