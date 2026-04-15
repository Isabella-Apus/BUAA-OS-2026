#include <mmu.h>
#include <pmap.h>
#include <print.h>

int magical_encrypt(int n) {
	if (n <= 0) {
		return 0;
	}
	int count = 0;
	while (n != 1) {
		count++;
		if (n % 2 == 0) {
			n = n / 2;
		} else {
			n = 3 * n + 1;
		}
	}
	return count;
}

int check_pte_va(u_long base, u_int pdeno, u_int pteno, int pteans) {
	u_long pte = pte_va(base, pdeno, pteno);
	int pte0 = magical_encrypt((int)((pte >> 0) & 0xff));
	int pte1 = magical_encrypt((int)((pte >> 8) & 0xff));
	int pte2 = magical_encrypt((int)((pte >> 16) & 0xff));
	int pte3 = magical_encrypt((int)((pte >> 24) & 0xff));
	int pteres = pte0 + pte1 + pte2 + pte3;
	if (pteans != pteres) {
		return -1;
	}
	return pteres;
}

int check_pde_va(u_long base, u_int pdeno, int pdeans) {
	u_long pde = pde_va(base, pdeno);
	int pde0 = magical_encrypt((int)((pde >> 0) & 0xff));
	int pde1 = magical_encrypt((int)((pde >> 8) & 0xff));
	int pde2 = magical_encrypt((int)((pde >> 16) & 0xff));
	int pde3 = magical_encrypt((int)((pde >> 24) & 0xff));
	int pderes = pde0 + pde1 + pde2 + pde3;
	if (pdeans != pderes) {
		return -1;
	}
	return pderes;
}

void test_selfmap() {
	u_long bases[10] = {0x00000000, 0x10000000, 0x7fc00000, 0x11400000, 0x51400000,
			    0x35000000, 0x23400000, 0x64800000, 0x70000000, 0x0cc00000};
	u_int pdenos[10] = {0, 1, 1023, 947, 812, 961, 408, 345, 711, 616};
	u_int ptenos[10] = {0, 1, 1023, 11, 1, 13, 15, 14, 20, 15};
	int pteanses[10] = {0, 10, 249, 85, 70, 45, 69, 90, 65, 69};
	int pdeanses[10] = {0, 8, 272, 157, 66, 57, 148, 107, 70, 170};
	int ptecount = 0, pdecount = 0;
	for (int i = 0; i < 10; i++) {
		int r;
		r = check_pte_va(bases[i], pdenos[i], ptenos[i], pteanses[i]);
		if (r >= 0) {
			ptecount++;
		}
		r = check_pde_va(bases[i], pdenos[i], pdeanses[i]);
		if (r >= 0) {
			pdecount++;
		}
	}
	if (ptecount < 10) {
		printk("Oh no! Your pte_va() is wrong!\n");
	} else {
		printk("Your pte_va() may be correct!\n");
	}
	if (pdecount < 10) {
		printk("Oh no! Your pde_va() is wrong!\n");
	} else {
		printk("Your pde_va() may be correct!\n");
	}
	if (ptecount < 10 || pdecount < 10) {
		panic("\n");
	}

	struct Page *p;
	page_alloc(&p);
	p->pp_ref++;
	Pde *pgdir = (Pde *)page2kva(p);
	u_int asid = 39;

	u_long vas[5] = {0x647ff000, 0x64800000, 0x64801000, 0x64c00000, 0x64c01000};
	for (int i = 0; i < 5; i++) {
		struct Page *pp;
		page_alloc(&pp);
		page_insert(pgdir, asid, pp, vas[i], PTE_V);
	}
	u_long anobases[3] = {0x01000000, 0x7fc00000, 0x64800000};
	int createanses[3] = {0, 0, 2};
	for (int i = 0; i < 3; i++) {
		if (create_self_map(pgdir, asid, anobases[i]) != createanses[i]) {
			panic("Oh no! Your create_self_map() or remove_all_self_map() is wrong!\n");
		}
	}
	printk("Your create_self_map() may be correct!\n");
	if (remove_all_self_map(pgdir, asid) != 3) {
		panic("Oh no! Your create_self_map() or remove_all_self_map() is wrong!\n");
	}
	printk("Your remove_all_self_map() may be correct!\n");
	printk("Congratulations! You passed the local test!\n");
}

void mips_init(u_int argc, char **argv, char **penv, u_int ram_low_size) {
	mips_detect_memory(ram_low_size);
	mips_vm_init();
	page_init();

	test_selfmap();

	halt();
}
