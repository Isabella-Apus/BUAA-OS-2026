#include <lib.h>
struct Ls_res res __attribute__((aligned(PAGE_SIZE)));
struct Ls_res ans
    __attribute__((aligned(PAGE_SIZE))) = {.file_name = {"file_1", "file_2"}, .count = 2};
int check_id __attribute__((aligned(PAGE_SIZE)));

void sort_res(struct Ls_res *res) {
	int cnt = res->count;
	char tmp[MAXLSENTRY];
	for (int i = 0; i < cnt - 1; i++) {
		for (int j = 0; j < cnt - i - 1; j++) {
			if (strcmp(res->file_name[j], res->file_name[j + 1]) > 0) {
				strcpy(tmp, res->file_name[j]);
				strcpy(res->file_name[j], res->file_name[j + 1]);
				strcpy(res->file_name[j + 1], tmp);
			}
		}
	}
}

void check_res(struct Ls_res *res, struct Ls_res *ans) {
	check_id++;
	sort_res(res);
	sort_res(ans);

	// check: count
	if (res->count == ans->count) {
		debugf("check_%d: \'count\' correct!\n", check_id);
	} else {
		debugf("check_%d: \'count\' wrong!!!\n", check_id);
		return;
	}

	// check: file_name
	for (int i = 0; i < ans->count; i++) {
		if (strcmp(res->file_name[i], "") == 0) {
			debugf("check_%d: one \'file_name\' is empty!\n", check_id);
			return;
		}
	}
	for (int i = 0; i < ans->count; i++) {
		if (strcmp(res->file_name[i], ans->file_name[i]) != 0) {
			debugf("check_%d: one \'file_name\' is wrong!\n", check_id);
			return;
		}
	}
	debugf("check_%d: \'file_name\' correct!\n", check_id);
}

int main() {
	file_list("/bin/", 0, &res);
	check_res(&res, &ans);
	return 0;
}
