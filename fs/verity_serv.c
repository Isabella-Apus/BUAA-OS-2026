#include "serv.h"
#include "verity_internal.h"
#include <fd.h>
#include <fsreq.h>
#include <lib.h>

struct Open {
	struct File *o_file;
	u_int o_fileid;
	int o_mode;
	struct Filefd *o_ff;
};

#define MAXOPEN 1024

extern struct Open opentab[MAXOPEN];

int open_lookup(u_int envid, u_int fileid, struct Open **po);

static int file_is_open(struct File *f) {
	for (int i = 0; i < MAXOPEN; i++) {
		if (pageref(opentab[i].o_ff) > 1 && opentab[i].o_file == f) {
			return 1;
		}
	}
	return 0;
}

void serve_seal(u_int envid, struct Fsreq_path *rq) {
	int r;
	struct File *f;

	if ((r = file_open(rq->req_path, &f)) < 0) {
		ipc_send(envid, r, 0, 0);
		return;
	}
	if (file_is_open(f)) {
		ipc_send(envid, -E_SEALED, 0, 0);
		return;
	}

	r = file_seal(rq->req_path);
	ipc_send(envid, r, 0, 0);
}

void serve_verify(u_int envid, struct Fsreq_path *rq) {
	int r;
	struct File *f;

	if ((r = file_open(rq->req_path, &f)) < 0) {
		ipc_send(envid, r, 0, 0);
		return;
	}

	r = file_verify(f);
	ipc_send(envid, r, 0, 0);
}

void serve_debug_corrupt(u_int envid, struct Fsreq_debug_corrupt *rq) {
	int r;

	r = file_debug_corrupt(rq->req_path, rq->req_block_index, rq->req_byte_offset,
			       rq->req_value);
	ipc_send(envid, r, 0, 0);
}
