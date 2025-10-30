#include <netinet/in.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <limits.h>
#include <ctype.h>
#include <argon2.h>
#include <fcntl.h>
#include <pthread.h>

//#define PORT 31415
#define MSGMAX 2048
#define READMAX 1048576

char errmsg[MSGMAX];

typedef struct {
    uint32_t user;
    uint32_t size;
    uint8_t action;
    uint8_t* data;
} Request;

typedef struct {
    uint32_t code;
    uint32_t size;
    uint8_t* data;
} Response;


void send_request(int fd, Request* request) {
    size_t total_size = sizeof(request->user) + sizeof(request->action) + sizeof(request->size) + request->size;
    uint8_t *buffer = malloc(total_size);
    
    memset(buffer, 0, total_size);

    memcpy(buffer, &(request->user), sizeof(request->user));
    memcpy(buffer + sizeof(request->user), &(request->action), sizeof(request->action));
    memcpy(buffer + sizeof(request->user) + sizeof(request->action), &(request->size), sizeof(request->size));
    memcpy(buffer + sizeof(request->user) + sizeof(request->action) + sizeof(request->size), request->data, request->size);

    write(fd, buffer, total_size);
    free(buffer);
}

int recv_request(int fd, Request* req) {
    uint8_t header[(sizeof(req->user) + sizeof(req->size) + sizeof(req->action))];
    if(read(fd, header, sizeof(header)) == 0) {
        return -1;
    }

    memcpy(&(req->user), header, sizeof(req->user));
    memcpy(&(req->action), header + sizeof(req->user), sizeof(req->action));
    memcpy(&(req->size), header + sizeof(req->user) + sizeof(req->action), sizeof(req->size));

    if(req->size == 0) {
        req->data = NULL;
        return 0;
    }

    req->data = (uint8_t*) malloc(req->size);

    if(read(fd, req->data, req->size) == 0) {
        if(req->data) free(req->data);
        return -1;
    }
    return 0;
}

void send_response(int fd, Response* rep) {
    size_t total_size = sizeof(rep->code) + sizeof(rep->size) + rep->size;
    uint8_t *buffer = malloc(total_size);
    
    memset(buffer, 0, total_size);

    memcpy(buffer, &(rep->code), sizeof(rep->code));
    memcpy(buffer + sizeof(rep->code), &(rep->size), sizeof(rep->size));
    memcpy(buffer + sizeof(rep->code) + sizeof(rep->size), rep->data, rep->size);

    write(fd, buffer, total_size);
    free(buffer);
}

int recv_response(int fd, Response* rep) {
    uint8_t header[(sizeof(rep->code) + sizeof(rep->size))];
    if(read(fd, header, sizeof(header)) == 0) {
        return -1;
    }

    memcpy(&(rep->code), header, sizeof(rep->code));
    memcpy(&(rep->size), header + sizeof(rep->code), sizeof(rep->size));

    if(rep->size == 0) {
        rep->data = NULL;
        return 0;
    }

    rep->data = (uint8_t*) malloc(rep->size);

    if(read(fd, rep->data, rep->size) == 0) {
        return -1;
    }

    return 0;
}
/* string to uint32. Check nonNumber and Overflow*/
int stou32(uint32_t* dest, char* str) {
    uint32_t ret = 0;

    while(*str) {
        if(!isdigit(*str)) {
            strcpy(errmsg, "Unexpected String is Inputted.");
            return 1;
        }

        uint32_t digit = *str - '0';
        if (ret > (UINT32_MAX - digit) / 10) {
            strcpy(errmsg, "Inputted integer overflowed.");
            return 2;
        }
        ret = ret * 10 + digit;

        ++str;
    }

    *dest = ret;
    return 0;
}

int stou8(uint8_t* dest, char* str) {
    uint8_t ret = 0;

    while(*str) {
        if(!isdigit(*str)) {
            strcpy(errmsg, "Unexpected String is Inputted.");
            return 1;
        }

        uint8_t digit = *str - '0';
        if (ret > (UINT8_MAX - digit) / 10) {
            strcpy(errmsg, "Inputted integer overflowed.");
            return 2;
        }
        ret = ret * 10 + digit;

        ++str;
    }

    *dest = ret;
    return 0;
}

int setRequest(Request* req, char* line) {
    req->size = 0;
    int setIdx = 0, fin = 0, ret;
    char* stLine = line;

    while(!fin) {
        fin = !(*line);
        if(! (*line == ' ' || *line == '\0')) {
            ++line;
            continue;
        }

        *line = '\0';
        switch(setIdx) {
        case 0:
            if((ret = stou32(&req->user, stLine)) > 0) return ret;
            break;
        
        case 1:
            if((ret = stou8(&req->action, stLine)) > 0) return ret;
            break;

        case 2:
            req->data = (uint8_t*) stLine;
            req->size = line - stLine + 1;
            break;
        
        default:
            strcpy(errmsg, "Argument exists more than expected.");
            return 3;
        }

        ++setIdx;

        if(fin) break;
        stLine = ++line;
    }

    if(setIdx < 2) {
        strcpy(errmsg, "Argument exists less than expected.");
        return 4;
    }

    return 0;
}

/* Return 1 when 0 0 0 is input */
int query(int client_fd, char* line) {
    if(strlen(line) <= 0) return 0;
    
    Request req;
    if(setRequest(&req, line) > 0) {
        fprintf(stderr, "Command Error: %s\n", errmsg);
        return 0;
    }

    send_request(client_fd, &req);

    Response rep;
    if(recv_response(client_fd, &rep) == -1) {
        printf("Connection was terminated\n");
        if(rep.data) free(rep.data);
        return 1;
    }

    if(req.user == 0 && rep.code == 0) {
        printf("%s\n", rep.data);
        if(rep.data) free(rep.data);
        return 1;
    }

    if(req.user == 0) {
        fprintf(stderr, "Failed to disconnect as %s\n", rep.data);
        if(rep.data) free(rep.data);
        return 0;
    }

    if(rep.code == 0 || rep.code == 9) {
        printf("%s\n", rep.data);
        if(rep.data) free(rep.data);
        return 0;
    }

    switch(req.action) {
    case 0:
        fprintf(stderr, "Failed to disconnect as %s\n", rep.data);
        break;
    case 1:
        fprintf(stderr, "Failed to log in as %s\n", rep.data);
        break;
    case 2:
        fprintf(stderr, "Failed to book as %s\n", rep.data);
        break;
    case 3:
        fprintf(stderr, "Failed to confirm booking as %s\n", rep.data);
        break;
    case 4:
        fprintf(stderr, "Failed to cancel booking as %s\n", rep.data);
        break;
    case 5:
        fprintf(stderr, "Failed to log out as %s\n", rep.data);
        break;
    default:
        fprintf(stderr, "Action %u is unknown.\n", req.action);
    }

    if(rep.data) free(rep.data);
    return 0;
}

void useFile(int client_fd, char *input) {
    char *buf = (char*) malloc(sizeof(char) * READMAX);

    int fd = open(input, O_RDONLY, 0755);
    if(fd == -1) {
        fprintf(stderr, "Open File Error.\n");
        return;
    }

    char* text = (char* ) malloc(sizeof(char) * READMAX);

    int len;
    register int i, j = 0;
    while((len = read(fd, buf, READMAX))) {
        for(i = 0; i < len; ++i) {
            if(buf[i] == '\n') {
                text[j] = '\0';

                if(query(client_fd, text) == 1) {
                    strcpy(text, "0");
                    query(client_fd, "text");
                    close(fd);
                    free(buf);
                    free(text);
                    return;
                }

                j = 0;
            }
            else text[j++] = buf[i];
        }
    }

    strcpy(text, "0 0 0");
    query(client_fd, text);
    close(fd);
    free(buf);
    free(text);
    return;
}  

void queryFile(int argc, char* argv[], int client_fd) {
    if(argc == 4) {
        useFile(client_fd, argv[3]);
        return;
    }

    for(int i = 3; i < argc; ++i) {
        printf("[%s]:\n", argv[i]);
        useFile(client_fd, argv[i]);
    }
}


int main(int argc, char* argv[]) {
    /* Init Connection */
    uint32_t port;
    if(argc < 3 || stou32(&port, argv[2])) {
        fprintf(stderr, "./pa3_client ip_address port [FILE]\n");
        return 1;
    }
    const char* ip_address = argv[1];

    int client_fd;
    struct sockaddr_in server_addr;
    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd == -1) {
        perror("Could not create socket");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, ip_address, &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    if (connect(client_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(1);
    }

    /* Query with File */
    if(argc > 3) {
        queryFile(argc, argv, client_fd);
        return 0;
    }

    /* Query with scanf */
    int val = 0;
    char *line;
    while(!val && (line = readline("$ ")) != NULL) {
        val = query(client_fd, line);
        if(line) free(line);
    }

    close(client_fd);

    return 0;
}
