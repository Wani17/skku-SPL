//#include "header.h"

#define MSGMAX 2000
char errmsg[MSGMAX];

int stou32(uint32_t* dest, char* str) {
    uint32_t ret = 0, lst;
    while(*str) {
        //Check for Only uint32_t. If changed, you should modify
        if(!isdigit(*str)) {
            strcpy(errmsg, "Unexpected String is Inputted.");
            return 1;
        }

        lst = ret;
        ret = ret * 10 + (*str - '0');
        if(ret < lst) {
            strcpy(errmsg, "Inputted integer overflowed.");
            return 2;
        }

        ++str;
    }

    *dest = ret;
    return 0;
}

int stou8(uint8_t* dest, char* str) {
    uint8_t ret = 0, lst;
    while(*str) {
        if(!isdigit(*str)) {
            strcpy(errmsg, "Unexpected String is Inputted.");
            return 1;
        }

        lst = ret;
        ret = ret * 10 + (*str - '0');
        if(ret < lst) {
            strcpy(errmsg, "Inputted integer overflowed.");
            return 2;
        }

        ++str;
    }

    *dest = ret;
    return 0;
}

int u32tos(char* dest, uint32_t uint) {
    int len = 0;
    while(uint) {
        dest[len++] = (uint%10) + '0';
        uint /= 10;
    }
    dest[len] = 0;

    for(int i = 0; i < (len >> 1); ++i) {
        dest[i] ^= dest[len - i - 1];
        dest[len - i - 1] ^= dest[i];
        dest[i] ^= dest[len - i - 1];
    }

    return len;
}
