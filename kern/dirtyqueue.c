#include <dirtyqueue.h>

void _dirty_check_valid(struct DirtyPageQueue *queue) {
	u_long queue_va = (u_long)queue;

	if (!(queue_va >= KERNBASE && queue_va < KSTACKTOP)) {
		panic("Invalid queue address: 0x%08lx", queue);
	}

	if (queue->magic != ENV_DIRTY_PAGE_QUEUE_MAGIC) {
		panic("Invalid queue: invalid magic, expected = 0x%08x, got = 0x%08x, queue at "
		      "0x%08lx",
		      ENV_DIRTY_PAGE_QUEUE_MAGIC, queue->magic, queue);
	}

	if (!((queue->front < ENV_MAX_DIRTY_LOG_COUNT) &&
	      (queue->back < ENV_MAX_DIRTY_LOG_COUNT))) {
		panic("Invalid queue: front = %u (should: [0, %u) ), back = %u (should [0, %u) ), "
		      "queue at 0x%08lx",
		      queue->front, ENV_MAX_DIRTY_LOG_COUNT, queue->back, ENV_MAX_DIRTY_LOG_COUNT,
		      queue);
	}

	if (!(queue->dirty_count <= ENV_MAX_DIRTY_LOG_COUNT)) {
		panic("Invalid queue: front = %u, back = %u, count = %u (should [0, %u]), queue at "
		      "0x%08lx",
		      queue->front, queue->back, queue->dirty_count, ENV_MAX_DIRTY_LOG_COUNT,
		      queue);
	}
}

void dirty_init(struct DirtyPageQueue *queue) {
	queue->magic = ENV_DIRTY_PAGE_QUEUE_MAGIC;
	memset(queue->env_dirty_pages, 0, sizeof(u_long) * ENV_MAX_DIRTY_LOG_COUNT);
	queue->front = 0;
	queue->back = 0;
	queue->dirty_count = 0;
}

int dirty_is_full(struct DirtyPageQueue *queue) {
	_dirty_check_valid(queue);
	return queue->dirty_count >= ENV_MAX_DIRTY_LOG_COUNT;
}

int dirty_is_empty(struct DirtyPageQueue *queue) {
	_dirty_check_valid(queue);
	return queue->dirty_count <= 0;
}

void dirty_add(struct DirtyPageQueue *queue, u_long new_dirty_page) {
	_dirty_check_valid(queue);
	if (dirty_is_full(queue)) {
		panic("Trying to add 0x%08lu into queue at 0x%08lu while it's full: front = %u "
		      "back = %u, count = %u",
		      new_dirty_page, queue, queue->front, queue->back, queue->dirty_count);
	}

	queue->env_dirty_pages[queue->front] = new_dirty_page;
	queue->front = (queue->front + 1) % ENV_MAX_DIRTY_LOG_COUNT;
	queue->dirty_count += 1;
}

u_long dirty_remove(struct DirtyPageQueue *queue) {
	_dirty_check_valid(queue);

	if (dirty_is_empty(queue)) {
		panic("Trying to remove element from queue at 0x%08lu while it's empty: front = %u "
		      "back = %u, count = %u",
		      queue, queue->front, queue->back, queue->dirty_count);
	}

	u_long data = queue->env_dirty_pages[queue->back];

	queue->back = (queue->back + 1) % ENV_MAX_DIRTY_LOG_COUNT;
	queue->dirty_count -= 1;

	return data;
}

void dirty_clear(struct DirtyPageQueue *queue) {
	_dirty_check_valid(queue);

	memset(queue->env_dirty_pages, 0, sizeof(u_long) * ENV_MAX_DIRTY_LOG_COUNT);
	queue->front = 0;
	queue->back = 0;
	queue->dirty_count = 0;
}
