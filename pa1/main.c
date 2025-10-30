#include "main.h"
#define TEXTMAX 10000000
#define tolower(c) ('A' <= c && c <= 'Z' ? c + 'a' - 'A' : c)
#define isblank(c) (c == ' ' || c == '\t' || c == '\n' || c == '\r')

int fd;
char buf;
int line, col;

char cmdChar;               //1)
char cmdWord[5000][5000];   //2) 3) 4)
int cmdWordExist[5000];     //2)
int cmdFail[5000];          //3)
int cmdWordMax;

char strNum[100];
int itos_(int n) {
    if(n == 0) {
        strNum[0] = '0', strNum[1] = '\0';
        return 1;
    }

	int len;
	for(len = 0; n; n /= 10, ++len) {
		strNum[len] = n % 10 + '0';
	}
    strNum[len] = '\0';
	
	for(int i = 0; i < len / 2; ++i) {
		strNum[i] ^= strNum[len - i - 1];
		strNum[len - i - 1] ^= strNum[i];
		strNum[i] ^= strNum[len - i - 1];
	}

	return len; 
}

void write1() {
    int len = itos_(line);
    strNum[len++] = ' ';
    strNum[len] = '\0';
    write(STDOUT_FILENO, strNum, len);
}

void write2(int i1, int i2) {
    int len = itos_(i1);
    strNum[len++] = ':';
    strNum[len] = '\0';
    write(STDOUT_FILENO, strNum, len);

    len = itos_(i2);
    strNum[len++] = ' ';
    strNum[len] = '\0';
    write(STDOUT_FILENO, strNum, len);
}

int strcmp_(char *s1, char *s2) {
    int i;
    for(i = 0; s1[i] && s2[i]; ++i) {
        if(s1[i] != s2[i]) return 1;
    }
    return (s1[i] || s2[i]);
}

int strlen_(char *s) {
    int i;
    for(i = 0; s[i]; ++i) {
        if(s[i] == '\n') {
            s[i] = '\0';
            break;
        }
    }

    return i;
}

char text[TEXTMAX];
int readText() {
    static int i = 1;
    static int len = 1;

    if(i == len) {
        i = 0, len = read(fd, text, TEXTMAX);
        if(len == 0) return 0;
    }

    buf = text[i++];
    return 1;
}

void mode1() {
    while(readText()) {
        if(tolower(buf) == cmdChar) {
            write2(line, col);
        }
        ++col;
        if(buf == '\n') ++line, col = 0;
    }
}

char gWord[5000];
int gNewLine = 0;
int getWord() {
    if(gNewLine) {
        gNewLine = 0;
        ++line, col = 0;
    }

    int isTooLong = 0;

    int i = 0;
    while(readText()) {
        ++col;
        if(isblank(buf)) {
            if(i == 0 && buf != '\n') continue;
            gWord[i] = '\0';

            if(buf == '\n') {
                gNewLine = 1;
                return 2;
            }
            return 1;
        }
        else if(isTooLong) continue;

        gWord[i++] = tolower(buf);
        if(i >= 4500) isTooLong = 1;
    }
    return 0;
}

void mode2() {
    int g, flag;
    while(1) {
        g = getWord();

        for(int i = 0; i < cmdWordMax; ++i) {
            if(!strcmp_(gWord, cmdWord[i])) {
                cmdWordExist[i] = 1;
            }
        }

        //EOF or NewLine
        if(g == 0 || g == 2) {
            flag = 1;
            for(int i = 0; i < cmdWordMax; ++i) {
                if(!cmdWordExist[i]) flag = 0;
                cmdWordExist[i] = 0;
            }

            if(flag) write1();
            if(g == 0) break;
        }   
    }
}   

void mode3(int len) {
    int curIdx = 1;
    while(readText()) {
        ++col;

        if(curIdx == len) {
            if(isblank(buf)) {
                write2(line, col - len);
                curIdx = cmdFail[curIdx-1];
            }
        }

        if(buf == '\n') {
            ++line, col = 0;
            curIdx = 1;
            continue;
        }

        while(curIdx && tolower(buf) != cmdWord[0][curIdx])
            curIdx = cmdFail[curIdx-1];
        
        if((curIdx == 0 && isblank(buf)) || tolower(buf) == cmdWord[0][curIdx])
            ++curIdx;
        
    }
}

void mode4() {
    int g;
    int cur = 0; //0: First Word not Found  1: After First Word   2: Could be Answer if Second Word Found  3:  Exist(Write)
    while(1) {
        g = getWord();
        switch(cur) {
        case 0:
            if(!strcmp_(gWord, cmdWord[0])) cur = 1;
            break;
        case 1:
            cur = 2;
            break;
        case 2:
            if(!strcmp_(gWord, cmdWord[1])) cur = 3;
            break;
        }

        if(g == 0 || g == 2) {
            if(cur == 3) write1();
            cur = 0;
            if(g == 0) break;
        }
    }
}

void init(int mode) {
    lseek(fd, 0, SEEK_SET);
    line = 1, col = 0;
    gNewLine = 0;

    int i, j;
    int len;

    switch(mode) {
    case 1:
        mode1();
        break;
    
    case 2:
        for(i = 0; i < cmdWordMax; ++i) cmdWordExist[i] = 0;
        mode2();
        break;
    
    case 3:
        len = strlen_(cmdWord[0]);
        for(i = 1, j = 0; i < len; i++) {
            while(j && cmdWord[0][i] != cmdWord[0][j])
                j = cmdFail[j-1];
        
            if((j == 0 && isblank(cmdWord[0][i])) || cmdWord[0][i] == cmdWord[0][j])
                cmdFail[i] = ++j;
        }

        mode3(len);
        break;
    
    case 4:
        mode4();
        break;
    }
    write(STDOUT_FILENO, "\n", 1);
}

char cmd[5000];
int query() {
    read(STDIN_FILENO, cmd, sizeof(cmd));

    int len = strlen_(cmd);

    if(!strcmp_(cmd, "PA1EXIT")) return 0;

    cmdWordMax = 0;
    int i, j, mode = 2;
    for(i = 0, j = 0; i < len; ++i) {
        switch(cmd[i]) {
        case '"':
            if(mode != 3) {
                mode = 3;
                cmdWord[cmdWordMax][j++] = '"';
            }
            break;

        case '*':
            mode = 4;
            cmdWord[cmdWordMax][j] = '\0';
            ++cmdWordMax, j = 0;
            break;

        case ' ':
        case 9: //tab
            if(mode != 3 && j != 0) {
                cmdWord[cmdWordMax][j] = '\0';
                ++cmdWordMax, j = 0;
                break;
            }
            else if(j == 0) break;
        default: // Add cmdWord if blank but mode == 3
            cmdWord[cmdWordMax][j++] = tolower(cmd[i]);
        }
    }

    if(j > 0) cmdWord[cmdWordMax++][j] = '\0';
    if(cmdWordMax == 1 && j == 1) mode = 1, cmdChar = cmdWord[0][0];

    init(mode);

    return 1;
}

int main(int argc, char **argv) {
	fd = open(argv[1], O_RDONLY, 0755);
	if(fd < 0) {
		exit(1);
	}

	while(query());

	return 0;
}
