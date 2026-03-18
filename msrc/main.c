#include "common.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Usage: %s <name for generated input file>\n", argv[0]);
        return 1;
    }

    FILE *fin = fopen(argv[1], "r");
    if (fin == NULL) {
        return 1;
    }

    int ncase = 0;
    if (fscanf(fin, "%d", &ncase) != 1) {
        fclose(fin);
        return 1;
    }

    for (int i = 0; i < ncase; i++) {
        char out_name[128];
        sprintf(out_name, "%s_temp%d.txt", argv[0], i);

        FILE *fout = fopen(out_name, "w");
        if (fout == NULL) {
            fclose(fin);
            return 1;
        }

        int l, r;
        if (fscanf(fin, "%d %d", &l, &r) == 2) {
            int rhs;
            int rhs_post;

            rhs = calc(l, r);
            rhs_post = post_calc(rhs);

            fprintf(fout, "%d %d\n", rhs, rhs_post);
        }
        fclose(fout);
    }

    fclose(fin);
    print_misc();
    return 0;
}