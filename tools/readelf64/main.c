#include <stdio.h>
#include <stdlib.h>

extern int readelf64(const void *binary, size_t size);

static void *readBinary(const char *fileName, long *fileSize) {
    FILE *fp = fopen(fileName, "rb");
    void *buf;

    if (fp == NULL) {
	perror("fopen");
	return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
	perror("fseek");
	fclose(fp);
	return NULL;
    }

    *fileSize = ftell(fp);
    if (*fileSize < 0) {
	perror("ftell");
	fclose(fp);
	return NULL;
    }

    if (fseek(fp, 0, SEEK_SET) != 0) {
	perror("fseek");
	fclose(fp);
	return NULL;
    }

    buf = malloc((size_t)*fileSize);
    if (buf == NULL) {
	perror("malloc");
	fclose(fp);
	return NULL;
    }

    if (fread(buf, 1, (size_t)*fileSize, fp) != (size_t)*fileSize) {
	perror("fread");
	free(buf);
	fclose(fp);
	return NULL;
    }

    fclose(fp);
    return buf;
}

int main(int argc, char **argv) {
    long fileSize;
    void *binary;
    int ret;

    if (argc != 2) {
	fprintf(stderr, "Usage: %s <elf-file>\n", argv[0]);
	return 1;
    }

    binary = readBinary(argv[1], &fileSize);
    if (binary == NULL) {
	return 1;
    }

    ret = readelf64(binary, (size_t)fileSize);

    free(binary);
    return ret;
}
