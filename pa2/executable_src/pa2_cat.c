#include "header.h"
#define TEXTMAX 1048576

int isDirectory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0) {
        return 0;
    }
    return S_ISDIR(statbuf.st_mode);
}

char *buf;
int printAll(int fd) {
    int len;
    while((len = read(fd, buf, TEXTMAX)) > 0) {
        write(STDOUT_FILENO, buf, len);
    }

    return 0;
}

int userInput() {
    char c;

    while((read(STDIN_FILENO, &c, 1) > 0)) {
        printf("%c", c);
    }

    return 0;
}

int main(int argc, char *argv[]) {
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

    //FILE이 입력되지 않는 경우 --> StdInput
    if(optind >= argc) {
        userInput();
        return 0;
    }

    buf = malloc(TEXTMAX * sizeof(char));
    char *text = NULL;
    int fd;

    for(int i = optind; i < argc; ++i) {
        text = argv[i];

        //StdInput
        if(!strcmp(text, "-")) {
            userInput();
        }

        //FILE
        else {
            if(isDirectory(text)) {
                fprintf(stderr, "pa2_cat: %s: Is a directory\n", text);
                continue;
            }

            //Open Err
            fd = open(text, O_RDONLY, 0755);
            
            if(fd == -1) {
                free(buf);

                switch(errno) {
                case ENOENT:
                    fprintf(stderr, "pa2_cat: %s: No such file or directory\n", text);
                    break;
                case EACCES:
                default:
                    fprintf(stderr, "pa2_cat: %s: Permission denied\n", text);
                    break;
                }
                
                continue;
            }
            

            printAll(fd);
            close(fd);
        }
    }
    
    free(buf);
    return 0;
}