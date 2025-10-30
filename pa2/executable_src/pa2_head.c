#include "header.h"
#define TEXTMAX 1048576

int stoi(long long *num, char *s) {
    long long ret = 0;

    while(*s) {
        if(!isdigit(*s)) {
            return 1;
        }
        ret = ret * 10 + (*s - '0');
        s++;
    }

    *num = ret;
    return 0;
}

int isDirectory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0) {
        return 0;
    }
    return S_ISDIR(statbuf.st_mode);
}

char *buf;
int printHead(int fd, long long line) {
    int len;
    int i;

    while(1) {
        len = read(fd, buf, TEXTMAX);
        if(len <= 0) return 0;

        for(i = 0; i < len; ++i) {
            if(buf[i] == '\n') {
                if(!(--line)) {
                    write(STDOUT_FILENO, buf, i+1);
                    return 0;
                }
            }
        }

        write(STDOUT_FILENO, buf, TEXTMAX);
    }

    return 0;
}

int userInput(long long line) {
    int len;
    char c;

    while(line && (len = read(STDIN_FILENO, &c, 1) > 0)) {
        printf("%c", c);
        if(c == '\n') {
            if(!(--line)) return 0;
        }
    }

    return 0;
}

int main(int argc, char *argv[]) {
    long long step = 10;

    struct option long_options[] = {
        {"lines", required_argument, NULL, 'n'},
        {NULL, 0, NULL, 0}
    };

    int opt;
    while((opt = getopt_long(argc, argv, "n:", long_options, NULL)) != -1) {
        switch(opt) {
        case 'n':
            if(stoi(&step, optarg)) {
                fprintf(stderr, "pa2_head: invalid number of lines: '%s'\n", optarg);
                return 1;
            }
            break;
        default:
            //fprintf(stderr, "pa2_head: Error Occured.\n");
            return 1;
        }
    }

    //FILE이 입력되지 않는 경우 --> StdInput
    if(optind >= argc) {
        userInput(step);
        return 0;
    }

    buf = malloc(TEXTMAX * sizeof(char));
    char *text = NULL;
    //int showTitle = optind+1 < argc; //FILE이 2개 이상
    int fd;

    for(int i = optind; i < argc; ++i) {
        text = argv[i];

        //StdInput
        if(!strcmp(text, "-")) {
            userInput(step);
        }

        //FILE
        else {
            if(isDirectory(text)) {
                //fprintf(stderr, "pa2_head: %s: Is a directory\n", text);
                fprintf(stderr, "pa2_head: cannot open '%s' for reading: No such file or directory\n", text);
                continue;
            }

            fd = open(text, O_RDONLY, 0755);

            //Open Err
            if(fd == -1) {
                fprintf(stderr, "pa2_head: cannot open '%s' for reading: No such file or directory\n", text);
                continue;
            }

            printHead(fd, step);
            close(fd);
        }
    }
    
    free(buf);
    return 0;
}