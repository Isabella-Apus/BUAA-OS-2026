#include <error.h>
#include <lib.h>
#include <mmu.h>
#include <syscall.h>

#define A ((void *)(USTACKTOP - 20 * PAGE_SIZE))
#define B ((void *)(USTACKTOP - 21 * PAGE_SIZE))
#define C ((void *)(USTACKTOP - 22 * PAGE_SIZE))
#define U ((void *)(USTACKTOP - 23 * PAGE_SIZE))

static int direct_trace_ref2(u_int a, u_int b) {
	return msyscall(SYS_trace_ref2, a, b, 0, 0, 0);
}

int main() {
	u_int self;
	int init_uu;
	int init_invalid_first_ok;
	int pair_ab_2;
	int ref_a_3;
	int ref_b_3;
	int ref_c_3;
	int direct_ab;
	int wrap_bc;
	int after_ab;
	int after_c;
	int edge_last_user_ok;
	int sample_now;
	int sample_sum;
	int r;
	int invalid_first;
	int a_first_now;
	int edge_last_user;
	int ref_a_now;

	self = syscall_getenvid();

	init_uu = syscall_trace_ref2((u_int)U, (u_int)U);
	debugf("^_^ init_uu = %d\n", init_uu);

	invalid_first = syscall_trace_ref2(ULIM, (u_int)U);
	init_invalid_first_ok = invalid_first == -E_INVAL;
	debugf("^_^ init_invalid_first_ok = %d\n", init_invalid_first_ok);

	r = syscall_mem_alloc(self, A, PTE_D);
	debugf("^_^ alloc_a_r = %d\n", r);

	a_first_now = syscall_trace_ref2((u_int)A, (u_int)U);
	debugf("^_^ a_first = %d\n", a_first_now);

	r = syscall_mem_map(self, A, self, B, PTE_D);
	debugf("^_^ map_a_b_r = %d\n", r);

	pair_ab_2 = syscall_trace_ref2((u_int)A, (u_int)B);
	debugf("^_^ pair_ab_2 = %d\n", pair_ab_2);

	r = syscall_mem_map(self, A, self, C, PTE_D);
	debugf("^_^ map_a_c_r = %d\n", r);

	ref_a_3 = syscall_trace_ref2((u_int)A, (u_int)U);
	ref_b_3 = syscall_trace_ref2((u_int)B, (u_int)U);
	ref_c_3 = syscall_trace_ref2((u_int)C, (u_int)U);
	debugf("^_^ ref_a_3 = %d\n", ref_a_3);
	debugf("^_^ ref_b_3 = %d\n", ref_b_3);
	debugf("^_^ ref_c_3 = %d\n", ref_c_3);

	direct_ab = direct_trace_ref2((u_int)A, (u_int)B);
	wrap_bc = syscall_trace_ref2((u_int)B, (u_int)C);
	debugf("^_^ direct_ab = %d\n", direct_ab);
	debugf("^_^ wrap_bc = %d\n", wrap_bc);

	r = syscall_mem_unmap(self, B);
	debugf("^_^ unmap_b_r = %d\n", r);

	after_ab = syscall_trace_ref2((u_int)A, (u_int)B);
	after_c = syscall_trace_ref2((u_int)C, (u_int)U);
	debugf("^_^ after_ab = %d\n", after_ab);
	debugf("^_^ after_c = %d\n", after_c);

	edge_last_user = syscall_trace_ref2(ULIM - 1, (u_int)U);
	edge_last_user_ok = edge_last_user == 0;
	debugf("^_^ edge_last_user_ok = %d\n", edge_last_user_ok);

	ref_a_now = syscall_trace_ref2((u_int)A, (u_int)U);
	sample_now = init_uu + init_invalid_first_ok + ref_a_now;
	sample_sum = sample_now + pair_ab_2 + direct_ab + wrap_bc;
	sample_sum = sample_sum + after_ab + after_c + edge_last_user_ok;
	debugf("^_^ sample_sum = %d\n", sample_sum);

	r = syscall_mem_unmap(self, A);
	debugf("^_^ unmap_a_r = %d\n", r);
	debugf("^_^ ref_a_0 = %d\n", syscall_trace_ref2((u_int)A, (u_int)U));
	debugf("^_^ ref_c_1 = %d\n", syscall_trace_ref2((u_int)C, (u_int)U));

	r = syscall_mem_unmap(self, C);
	debugf("^_^ unmap_c_r = %d\n", r);
	debugf("^_^ final_c = %d\n", syscall_trace_ref2((u_int)C, (u_int)U));

	return 0;
}
