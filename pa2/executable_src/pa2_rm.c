#include "header.h"
#define PATH_MAX 1048576
#define TEXTMAX 1048576
#define isOpenFileErr(x, text) if(x == -1) {openFileErr(text); return 1;}

int isDirectory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0) {
        return -1;
    }
    return S_ISDIR(statbuf.st_mode);
}

int main(int argc, char *argv[]) {
    //Input
    struct option long_options[] = {
        {NULL, 0, NULL, 0}
    };

    int opt;
    while((opt = getopt_long(argc, argv, "", long_options, NULL)) != -1) {
        switch(opt) {
        default:
            //fprintf(stderr, "pa2_rm: Error Occured.\n");
            return 1;
        }
    }

    /* Err: no argument */
    if(optind >= argc) {
        fprintf(stderr, "pa2_rm: missing file operand\n");
        return 1;
    }

    /* pa2_rm SOURCE... DIRECTORY */
    for(int i = optind; i < argc; ++i) {
        switch(isDirectory(argv[i])) {
        case -1:
        case 1:
            fprintf(stderr, "pa2_rm: cannot remove '%s': No such file or directory\n", argv[i]);
            break;
        case 0:
            unlink(argv[i]);
        }
    }

    return 0;
}