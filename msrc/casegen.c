#include <stdio.h>
#include <stdlib.h>

void case_gen(FILE *fp, int seed) {
    int l = (seed + 1);
    int r = (seed + 1) * 2;
    fprintf(fp, "%d %d\n", l, r);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <ncase> <name for generated input file>\n", argv[0]);
        return 1;
    }

    int ncase = atoi(argv[1]);

    FILE *fp = fopen(argv[2], "w");
    if (fp == NULL) {
        return 1;
    }

    fprintf(fp, "%d\n", ncase);

    for (int i = 0; i < ncase; i++) {
        case_gen(fp, i);
    }

    fclose(fp);
    return 0;
}