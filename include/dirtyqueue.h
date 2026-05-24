#ifndef _DIRTY_QUEUE_H_
#define _DIRTY_QUEUE_H_

#include <mmu.h>
#include <printk.h>
#include <types.h>

#define ENV_DIRTY_PAGE_QUEUE_MAGIC 0x32534448
#define ENV_MAX_DIRTY_LOG_COUNT 32

struct DirtyPageQueue {
	u_int magic;
	u_long env_dirty_pages[ENV_MAX_DIRTY_LOG_COUNT];
	u_int front;
	u_int back;
	u_int dirty_count;
};

void dirty_init(struct DirtyPageQueue *queue);
int dirty_is_full(struct DirtyPageQueue *queue);
int dirty_is_empty(struct DirtyPageQueue *queue);
void dirty_add(struct DirtyPageQueue *queue, u_long new_dirty_page);
u_long dirty_remove(struct DirtyPageQueue *queue);
void dirty_clear(struct DirtyPageQueue *queue);

#endif
