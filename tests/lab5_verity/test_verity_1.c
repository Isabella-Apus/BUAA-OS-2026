#include <error.h>
#include <lib.h>
#include <string.h>

static void expect_eq(int got, int want, const char *step) {
	if (got != want) {
		user_panic("case1 sample: %s returned %d, expected %d", step, got, want);
	}
}

static void expect_nonneg(int got, const char *step) {
	if (got < 0) {
		user_panic("case1 sample: %s returned %d, expected non-negative", step, got);
	}
}

static void finish(void) {
	int r;
	syscall_read_dev(&r, 0x10000010, 4);
}

static void create_text_file(const char *path, const char *data) {
	int fd, r;
	u_int len;

	fd = open(path, O_CREAT | O_RDWR | O_TRUNC);
	expect_nonneg(fd, "open file for create");
	len = strlen(data);
	if (len != 0) {
		r = write(fd, data, len);
		expect_eq(r, len, "write initial content");
	}
	expect_eq(close(fd), 0, "close created file");
}

static void check_text_file(const char *path, const char *data) {
	char buf[64];
	int fd, r;
	u_int len;

	fd = open(path, O_RDONLY);
	expect_nonneg(fd, "open sealed file read-only");
	memset(buf, 0, sizeof(buf));
	len = strlen(data);
	r = read(fd, buf, len);
	expect_eq(r, len, "read sealed file content");
	if (strcmp(buf, data) != 0) {
		user_panic("case1 sample: sealed file content mismatch");
	}
	expect_eq(close(fd), 0, "close sealed file after read");
}

int main(void) {
	char buf[8];
	int fd;
	const char *msg = "hello verity";

	debugf("verity 1 begin\n");

	create_text_file("/v1_empty", "");
	expect_eq(fseal("/v1_empty"), 0, "fseal empty file");
	expect_eq(fverify("/v1_empty"), 0, "fverify empty file");
	fd = open("/v1_empty", O_RDONLY);
	expect_nonneg(fd, "open sealed empty file");
	expect_eq(read(fd, buf, sizeof(buf)), 0, "read sealed empty file");
	expect_eq(close(fd), 0, "close sealed empty file");
	debugf("verity 1 empty seal verify ok\n");

	create_text_file("/v1_short", msg);
	expect_eq(fseal("/v1_short"), 0, "fseal short file");
	expect_eq(fverify("/v1_short"), 0, "fverify short file");
	expect_eq(fseal("/v1_short"), 0, "repeat fseal short file");
	expect_eq(fverify("/v1_short"), 0, "fverify short file after repeat seal");
	debugf("verity 1 short seal verify ok\n");

	check_text_file("/v1_short", msg);
	debugf("verity 1 readonly content ok\n");

	debugf("verity 1 ok\n");
	finish();
	return 0;
}
