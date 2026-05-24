#include <error.h>
#include <lib.h>
#include <limits.h>

#define RW_PAGES_SIZE 64
#define RO_PAGES_SIZE 32

#define WRITE_PAGES_COUNT 43

#define MAX_COLLECT_PAGES 64

#define BEGIN_ADDR 0x50000000

int main() {
	debugf("BEGIN OF TEST\n");
	// 准备用于测试的可写页与只读页
	u_long rw_pages[RW_PAGES_SIZE] = {0};
	u_long ro_pages[RO_PAGES_SIZE] = {0};

	for (int i = 0; i < RW_PAGES_SIZE; i += 1) {
		u_long current_addr = BEGIN_ADDR + i * 0x2000;

		rw_pages[i] = current_addr;
	}

	for (int i = 0; i < RO_PAGES_SIZE; i += 1) {
		u_long current_addr = BEGIN_ADDR + i * 0x2000 + 0x1000;

		ro_pages[i] = current_addr;
	}

	u_long min_addr = ULONG_MAX;
	u_long max_addr = 0;

	for (int i = 0; i < RW_PAGES_SIZE; i += 1) {
		u_long current_page = rw_pages[i];

		if (current_page < min_addr) {
			min_addr = current_page;
		}

		if (current_page > max_addr) {
			max_addr = current_page;
		}
	}

	for (int i = 0; i < RO_PAGES_SIZE; i += 1) {
		u_long current_page = ro_pages[i];

		if (current_page < min_addr) {
			min_addr = current_page;
		}

		if (current_page > max_addr) {
			max_addr = current_page;
		}
	}

	debugf("min addr = 0x%08lx, max addr = 0x%08lx\n", min_addr, max_addr);

	// 取消地址范围内的映射
	for (u_long current_va = min_addr; current_va <= (max_addr); current_va += PAGE_SIZE) {
		panic_on(syscall_mem_unmap(0, (void *)current_va));
	}

	// 分配可写页
	for (int i = 0; i < RW_PAGES_SIZE; i += 1) {
		panic_on(syscall_mem_alloc(0, (void *)rw_pages[i], PTE_V | PTE_D));
	}

	// 分配只读页
	for (int i = 0; i < RO_PAGES_SIZE; i += 1) {
		panic_on(syscall_mem_alloc(0, (void *)ro_pages[i], PTE_V));
	}

	u_long size = max_addr - min_addr + PAGE_SIZE;

	debugf("[1 / 4] OK: Prepareation\n");

	// 开启脏页记录
	int ret = syscall_start_dirty_log(min_addr, size);

	if (ret != RW_PAGES_SIZE) {
		user_panic("ERROR: unexpected ret value from syscall_start_dirty_log = %d\n", ret);
	} else {
		debugf("[2 / 4] OK: syscall_start_dirty_log\n");
	}

	// 设置用户脏页处理函数
	ret = syscall_set_dirty_log_entry(dirty_page_full_entry);

	if (ret != 0) {
		user_panic("ERROR: unexpected ret value from syscall_set_dirty_log_entry = %d",
			   ret);
	} else {
		debugf("[3 / 4] OK: syscall_set_dirty_log_entry\n");
	}

	// 写入被追踪的页面
	for (int i = 0; i < WRITE_PAGES_COUNT; i += 1) {
		*(int *)rw_pages[i] = i;
	}

	debugf("[4 / 4] OK: Write logged page\n");

	int actual_log_entry_count = 0;

	// 读取未被用户态处理的剩余页面
	debugf("Remaining entries: \n");
	while (1) {
		u_long current_entry = 0;
		int ret = syscall_get_dirty_log(&current_entry);

		if (ret == -E_DIRTY_EMPTY) {
			break;
		}

		if (ret < 0) {
			user_panic("ERROR: unexpected return value from syscall_get_dirty_log = %d",
				   ret);
			break;
		}

		debugf("[%02d] = [0x%08lx]\n", actual_log_entry_count, current_entry);

		actual_log_entry_count += 1;

		if (actual_log_entry_count >= MAX_COLLECT_PAGES) {
			break;
		}
	}

	debugf("END OF TEST\n");

	return 0;
}
