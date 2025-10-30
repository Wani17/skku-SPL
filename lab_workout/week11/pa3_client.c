#include "header.h"
#include "socket.c"
#include "stoi.c"

#define READMAX 1048576

int client_fd;
void initClientSocket() {
    struct sockaddr_in server_addr;
    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(31415);
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    if(connect(client_fd, (struct sockaddr*) &server_addr, sizeof(server_addr)) == -1) {
        perror("connect");
        exit(1);
    }
}

//extern char errmsg[MSGMAX];

int segInput(Request* ret, char* line) {
    int r;

    memset(ret, 0, sizeof(*ret));
    char* st = line;

    int fin = 0, mode = 0;

    while(!fin) {
        fin = !(*line);

        if(! (*line == ' ' || *line == '\0')) {
            ++line;
            continue;
        }
        
        /* 하나의 Arg를 정할 수 있는 경우*/

        *line = '\0';

        switch(mode) {
        case 0: /* First Arg (=User)*/
            if((r = stou32(&(ret->user), st)) > 0) return r;
            break;

        case 1: /* Second Arg (=Action)*/
            if((r = (stou8(&(ret->action), st))) > 0) return r;
            break;

        case 2 /* Third Arg (=String)*/:
            ret->value = (uint8_t* ) st;
            ret->size = line - st + 1;
            break;

        default:
            strcpy(errmsg, "Argument exists more than expected.");
            return 3;
        }
        
        ++mode;

        if(fin) break;
        st = ++line;
    }

    if(ret->user == 0) return 0;

    if(mode < 2) {
        strcpy(errmsg, "Argument exists less than expected.");
        return 4;
    }

    return 0;
}

int query(char* line, Response *rep) {
    if(strlen(line) <= 0) return 0;

    /* 1. Send Request */

    Request req;
    if(segInput(&req, line) > 0) {
        fprintf(stderr, "Command Error: %s\n", errmsg);
        return 0;
    }

    if(req.action > 5) {
        fprintf(stderr, "Auction %u is unknown.\n", req.action);
        return 0;
    }

    send_request(client_fd, &req);

    /* 2. Recv Response */
    if(recv_response(client_fd, rep) == -1) {
        printf("Connection was terminated\n");
        return 1;
    }

    if(req.user == 0 && rep->code == 0) {
        printf("%s\n", rep->data);
        //close(client_fd);
        return -1;
    }

    /* 정상 작동됐을 때 출력 */
    if(rep->code == 0) {
        printf("%s\n", rep->data);
        return 0;
    }

    /* 오류가 발생했을 때 출력 */
    switch(req.action) {
    case 0:
        fprintf(stderr, "Failed to disconnect as %s\n", rep->data);
        break;
    case 1:
        fprintf(stderr, "Failed to log in as %s\n", rep->data);
        break;
    case 2:
        fprintf(stderr, "Failed to book as %s\n", rep->data);
        break;
    case 3:
        fprintf(stderr, "Failed to confirm booking as %s\n", rep->data);
        break;
    case 4:
        fprintf(stderr, "Failed to cancel booking as %s\n", rep->data);
        break;
    case 5:
        fprintf(stderr, "Failed to log out as %s\n", rep->data);
        break;
    default:
        fprintf(stderr, "Auction %u is unknown.\n", req.action);
    }

    return 0;
}

int setQuery(char* line) {
    //return 0;
    Response rep;
    memset(&rep, 0, sizeof(rep));
    
    int r = query(line, &rep);
    //if(line) free(line);
    if(rep.data) free(rep.data);

    return r;
}

void useFile(char *input) {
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

                if(setQuery(text) == 1) {
                    strcpy(text, "0");
                    setQuery("text");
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

    strcpy(text, "0");
    setQuery(text);
    close(fd);
    free(buf);
    free(text);
    return;
}  

int main(int argc, char* argv[]) {
    /* FILE */
    initClientSocket(&client_fd);

    if(argc > 1) {
        for(int i = 1; i < argc; ++i) {
            printf("[%s]:\n", argv[i]);
            useFile(argv[i]);
        }
        return 0;
    }

    int r = 0;
    char *line;
    while(!r && (line = readline("$ ")) != NULL) {
        Response rep;
        memset(&rep, 0, sizeof(rep));
        
        r = query(line, &rep);
        if(line) free(line);
        if(rep.data) free(rep.data);
        //printf("%d\n", r);
        //if(r == -1) break;
    }

    close(client_fd);
    return 0;
}