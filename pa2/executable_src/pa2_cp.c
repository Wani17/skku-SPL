#include "header.h"
#define PATH_MAX 1048576
#define TEXTMAX 1048576

int isDirectory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0) {
        return -1;
    }
    return S_ISDIR(statbuf.st_mode);
}

int compare_paths(const char* path1, const char* path2) {
    char resolved_path1[PATH_MAX];
    char resolved_path2[PATH_MAX];

    if (realpath(path1, resolved_path1) == NULL) {
        return 0;
    }

    if (realpath(path2, resolved_path2) == NULL) {
        return 0;
    }

    return strcmp(resolved_path1, resolved_path2) == 0;
}

int getfileName(char** dest, const char* src) {
    char *lastSlash = strrchr(src, '/');

    if (lastSlash != NULL) {
        *dest = strdup(lastSlash + 1);
        if(*dest == NULL) {
            return 1;
        }

    } else {
        *dest = strdup(src);
        if (*dest == NULL) {
            return 1;
        }
    }

    return 0;
}

int copyText(int src, int dest) {
    char *buf = malloc(TEXTMAX * sizeof(char));
    int len;
    while((len = read(src, buf, TEXTMAX)) > 0) {
        write(dest, buf, len);
    }

    free(buf);
    close(src);
    close(dest);

    return 0;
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
            return 1;
        }
    }

    /* Err: no argument */
    if(optind >= argc) {
        fprintf(stderr, "pa2_cp: missing file operand\n");
        return 1;
    }

    /* Err: one argument */
    if(argc - optind == 1) {
        fprintf(stderr, "pa2_cp: missing destination file operand after '%s'\n", argv[1]);
        return 1;
    }

    char *DEST = argv[argc - 1];
    int DESTLEN = strlen(DEST);

    int fd1, fd2;

    if(argc - optind == 2) {
        fd1 = open(argv[1], O_RDONLY, 0755);
        if(fd1 == -1) {
            switch(errno) {
            case ENOENT:
                fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", argv[1]);
                break;
            case EACCES:
            default:
                fprintf(stderr, "pa2_cp: cannot open '%s' for reading: Permission denied\n", argv[1]);
                break;
            }
            close(fd1);
            return 1;
        }

        char *DIR = NULL;
        for(int i = DESTLEN-1; i > 0; --i) {
            if(DEST[i] == '/') {
                DIR = malloc((i+1) * sizeof(char));
                strncpy(DIR, DEST, i);
                break;
            }
        }

        if(DIR != NULL) {
            switch(isDirectory(DIR)) {
            case -1:
                switch(errno) {
                case ENOENT:
                    fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", DEST);
                    break;
                case EACCES:
                default:
                    fprintf(stderr, "pa2_cp: cannot stat '%s': Permission denied\n", DEST);
                }
                close(fd1);
                free(DIR);
                return 1;
            case 0:
                fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", DEST);
                close(fd1);
                free(DIR);
                return 1;
            case 1:
                free(DIR);
            }
        }

        switch(isDirectory(DEST)) {
        case 0:
            if(compare_paths(argv[1], DEST)) {
                //fprintf(stderr, "pa2_cp: '%s' and '%s' are the same file\n", argv[1], DEST);
                close(fd1);
                return 1;
            }
        case -1:
            fd2 = open(DEST, O_WRONLY | O_TRUNC | O_CREAT, 0755);
            if(fd2 == -1) {
                switch(errno) {
                case ENOENT:
                    fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", DEST);
                    break;
                case EACCES:
                default:
                    fprintf(stderr, "pa2_cp: cannot stat '%s': Permission denied\n", DEST);
                    break;
                }
                close(fd1);
                close(fd2);
                return 1;
            }

            copyText(fd1, fd2);
            close(fd1);
            close(fd2);
            return 0;

        case 1:
            break;
        }
    }

    switch(isDirectory(DEST)) {
    case -1:
        switch(errno) {
        case ENOENT:
            fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", DEST);
            break;
        case EACCES:
        default:
            fprintf(stderr, "pa2_cp: cannot stat '%s': Permission denied\n", DEST);
        }
        return 1;
    
    case 0:
        //fprintf(stderr, "pa2_cp: cannot stat '%s': Is not a directory\n", DEST);
        fprintf(stderr, "pa2_cp: cannot stat '%s': Permission denied\n", DEST);
        return 1;
    }

    /* pa2_cp SOURCE... DIRECTORY */
    for(int i = optind; i < argc-1; ++i) {
        fd1 = open(argv[i], O_RDONLY, 0755);
        if(fd1 == -1) {
            switch(errno) {
            case ENOENT:
                fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", argv[1]);
                break;
            case EACCES:
            default:
                fprintf(stderr, "pa2_cp: cannot open '%s' for reading: Permission denied\n", argv[1]);
                break;
            }
            close(fd1);
            continue;
        }

        // DIRECTORY/FILENAME
        char *FILENAME;
        //strcpy(FILENAME, basename(argv[i]));
        getfileName(&FILENAME, argv[i]);

        int FILENAMELEN = strlen(FILENAME);

        char *NEW_DEST = malloc(DESTLEN + FILENAMELEN + 2);
        if(DEST[DESTLEN-1] == '/')
            snprintf(NEW_DEST, DESTLEN + FILENAMELEN + 2, "%s%s", DEST, FILENAME);
        else
            snprintf(NEW_DEST, DESTLEN + FILENAMELEN + 2, "%s/%s", DEST, FILENAME);
        free(FILENAME);

        if(compare_paths(argv[i], NEW_DEST)) {
            //fprintf(stderr, "pa2_cp: '%s' and '%s' are the same file\n", argv[i], NEW_DEST);
            free(NEW_DEST);
            close(fd1);
            continue;
        }

        fd2 = open(NEW_DEST, O_WRONLY | O_CREAT | O_TRUNC, 0755);

        if(fd2 == -1) {
            switch(errno) {
            case ENOENT:
                fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", NEW_DEST);
                break;
            case EACCES:
            default:
                fprintf(stderr, "pa2_cp: cannot stat '%s': Permission denied\n", NEW_DEST);
            }
        }
        else copyText(fd1, fd2);

        close(fd1);
        close(fd2);
        free(NEW_DEST);
    }

    return 0;
}