//#include "header.h"
//#include "stoi.c"

#define MEMORY_USAGE 512
#define SALT_SIZE 16
#define HASH_SIZE 32
#define HASHED_PASSWORD_SIZE 128
#define TMPMAX 200
#define READMAX 1048576
//extern char errmsg[500];

void generate_salt(uint8_t *salt) {
    int fd = open("/dev/urandom", O_RDONLY);
    read(fd, salt, SALT_SIZE);
    close(fd);
}

void hash_password(char *password, char *hashed_password) {
    uint8_t salt[SALT_SIZE];
    generate_salt(salt);
    char hash[HASHED_PASSWORD_SIZE];
    argon2id_hash_encoded(2, MEMORY_USAGE, 1, password, strlen(password), salt, SALT_SIZE, HASH_SIZE, hash, HASHED_PASSWORD_SIZE);
    strcpy(hashed_password, hash);
}

int validate_password(char* password_to_validate, char* hashed_password) {
    if(argon2id_verify(hashed_password, password_to_validate, strlen(password_to_validate)) == ARGON2_OK) {
        return 1;
    } else{
        return 0;
    }
}

int find_user(uint32_t user, char* password, uint32_t size) {
    int fd = open("/tmp/passwords.tsv", O_CREAT | O_RDWR | O_APPEND, 0755);
    if(fd == -1) {
        return 9;
    }

    char* buf = (char*) malloc(sizeof(char) * READMAX);
    char* tmp = (char*) malloc(sizeof(char) * TMPMAX);

    int findPas = 0, readLen = 0;
    register int i = 0, j = 0;
    while((readLen = read(fd, buf, READMAX))) {
        for(i = 0; i < readLen; ++i) {
            if(buf[i] == '\t') {
                tmp[j] = 0;
                j = 0;

                uint32_t duser;
                if(stou32(&duser, tmp) < 0) continue;
                
                findPas = (user == duser);
                continue;
            }
            
            else if(buf[i] == '\n') {
                tmp[j] = 0;
                j = 0;

                if(findPas) break;
            }

            else tmp[j++] = buf[i];
        }
    }

    password[size] = 0;

    //User Info Exist
    if(findPas) {
        int ret = validate_password(password, tmp);
        close(fd);
        free(buf);
        free(tmp);
        return !ret;
    }

    char hashed_password[HASHED_PASSWORD_SIZE];
    hash_password(password, hashed_password);

    char userStr[11];
    int len = u32tos(userStr, user);

    write(fd, userStr, len);
    write(fd, "\t", 1);

    len = strlen(hashed_password);
    write(fd, hashed_password, len);
    write(fd, "\n", 1);

    close(fd);
    free(buf);
    free(tmp);
    return 0;
}