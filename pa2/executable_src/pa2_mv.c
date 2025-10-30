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

void openFileErr(char* text) {
    switch(errno) {
    case EACCES:
        fprintf(stderr, "pa2_mv: cannot stat '%s': Permission denied\n", text);
        break;
    case ENOENT:
    default:
        fprintf(stderr, "pa2_mv: cannot stat '%s': No such file or directory\n", text);
        break;
    }
}

int haveError(const char* path) {
    struct stat statbuf;
    if(stat(path, &statbuf) != 0) return errno;
    else return 0;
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
            //fprintf(stderr, "pa2_mv: Error Occured.\n");
            return 1;
        }
    }

    /* Err: no argument */
    if(optind >= argc) {
        fprintf(stderr, "pa2_mv: missing file operand\n");
        return 1;
    }

    /* Err: one argument */
    if(argc - optind == 1) {
        fprintf(stderr, "pa2_mv: missing destination file operand after '%s'\n", argv[1]);
        return 1;
    }

    char *DEST = argv[argc-1];
    size_t DESTLEN = strlen(DEST);

    if(argc - optind == 2) {
        int isdir = 0;
        switch(isdir = isDirectory(argv[1])) {
        case 0:
        case 1:
            break;
        
        default:
            switch(errno) {
            case ENOENT:
                fprintf(stderr, "pa2_mv: cannot stat '%s': No such file or directory\n", argv[1]);
                return 1;
            case EACCES:
            default:
                fprintf(stderr, "pa2_mv: cannot move '%s' to '%s: Permission denied\n", argv[1], argv[2]);
                return 1;
            }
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
                    fprintf(stderr, "pa2_mv: cannot stat '%s': No such file or directory\n", DEST);
                    break;
                case EACCES:
                default:
                    fprintf(stderr, "pa2_mv: cannot move '%s' to '%s: Permission denied\n", argv[1], argv[2]);
                    break;
                }
                free(DIR);
                return 1;
            case 0:
                fprintf(stderr, "pa2_mv: cannot stat '%s': No such file or directory\n", DEST);
                free(DIR);
                return 1;
            case 1:
                free(DIR);
            }
        }


        switch(isDirectory(DEST)) {
        case 0:
            if(compare_paths(argv[1], DEST)) {
                fprintf(stderr, "pa2_mv: '%s' and '%s' are the same file\n", argv[1], DEST);
                return 1;
            }
        
        case -1:
            if(rename(argv[1], DEST) == -1) {
                switch(errno) {
                case EINVAL:
                    fprintf(stderr, "pa2_mv: cannot move '%s' to a subdirectory of itself, '%s'\n", argv[1], DEST);
                    return 1;
                case EACCES:
                default:
                    fprintf(stderr, "pa2_mv: cannot move '%s' to '%s: Permission denied\n", argv[1], argv[2]);
                    return 1;
                }
            }
            return 0;

        case 1:
            break;
        }

    }

    switch(haveError(DEST)) {
    case ENOENT:
        fprintf(stderr, "pa2_cp: cannot stat '%s': No such file or directory\n", DEST);
        return 1;
    }
    
    for(int i = optind; i < argc - 1; ++i) {
        char *FILENAME;
        getfileName(&FILENAME, argv[i]);

        int FILENAMELEN = strlen(FILENAME);

        char *NEW_DEST = malloc(DESTLEN + FILENAMELEN + 2);
        if(DEST[DESTLEN-1] == '/')
            snprintf(NEW_DEST, DESTLEN + FILENAMELEN + 2, "%s%s", DEST, FILENAME);
        else
            snprintf(NEW_DEST, DESTLEN + FILENAMELEN + 2, "%s/%s", DEST, FILENAME);
        free(FILENAME);


        if(haveError(argv[i])) {
            switch(haveError(argv[i])) {
            case ENONET:
                fprintf(stderr, "pa2_mv: cannot stat '%s': No such file or directory\n", argv[i]);
                break;
            
            case EACCES:
            default:
                fprintf(stderr, "pa2_mv: cannot move '%s' to '%s: Permission denied\n", argv[i], NEW_DEST);
                break;
            }
        }

        else if(compare_paths(argv[i], NEW_DEST)) {
            fprintf(stderr, "pa2_mv: '%s' and '%s' are the same file\n", argv[i], NEW_DEST);
        }

        else if(rename(argv[i], NEW_DEST) == -1) {
            switch(errno) {
            case EINVAL:
                fprintf(stderr, "pa2_mv: cannot move '%s' to a subdirectory of itself, '%s'\n", argv[i], NEW_DEST);
                break;
            case EACCES:
            default:
                fprintf(stderr, "pa2_mv: cannot move '%s' to '%s': Permission denied\n", argv[i], NEW_DEST);
                break;
            }
        }

        free(NEW_DEST);
    }
    return 0;
}