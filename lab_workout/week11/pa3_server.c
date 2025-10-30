#include "header.h"
#include "socket.c"
#include "stoi.c"
#include "login.c"

//extern char errmsg[500];

/* 현재 접속중인 유저. */
/* TODO: 여러 유저가 접속할 수 있도록 수정 필요 */
uint32_t cur_user = 0;

#define BOOKMAX 256
uint32_t book[BOOKMAX+1]; /* 1 ... 256 */

int server_fd, client_fd;
void handle_exit() {
    close(client_fd);
    close(server_fd);
    cur_user = 0;
}
void LoginSend(uint32_t code) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Logged in successfully.");
        break;
    case 1:
        strcpy(errmsg, "password is incorrect.");
        break;
    case 2:
        strcpy(errmsg, "already logged in.");
        break;
    case 3:
        strcpy(errmsg, "password not inputted.");
        break;
    case 9:
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 9;
    }

    
    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    send_response(client_fd, &rep);
}

void Login(Request *req) {
    //Already logged in account
    if(cur_user > 0) {
        LoginSend(2);
        return;
    }

    else if(req->size == 0) {
        LoginSend(3);
        return;
    }

    int r;
    if((r = find_user(req->user, (char*) req->value, req->size)) == 0) {
        cur_user = req->user;
    }

    LoginSend(r);
}

void BookSend(uint32_t code, uint32_t a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Seat ");
        
        char s[11];
        u32tos(s, a);
        strcat(errmsg, s);
        strcat(errmsg, " booked.");
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    case 2:
        strcpy(errmsg, "seat is unavailable.");
        break;
    case 3:
        strcpy(errmsg, "seat number is out of range.");
        break;
    case 4:
        strcpy(errmsg, "Invalid Argument: Not a positive integer.");
        break;
    case 5:
        strcpy(errmsg, "Invalid Argument: Overflow occured.");
        break;
    case 6:
        strcpy(errmsg, "user does not match logged in account.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 9;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    send_response(client_fd, &rep);
}

void Book(Request *req) {
    if(cur_user == 0) {
        BookSend(1, 0);
        return;
    }

    else if(req->user != cur_user) {
        BookSend(1, 0);
        return;
    }

    uint32_t arg;
    int r;
    if((r = stou32(&arg, (char*) req->value)) > 0) {
        BookSend(3, 0); //r = 0 ~ 2
    }

    else if(arg <= 0 || arg > BOOKMAX) {
        BookSend(3, 0);
    }

    else if(book[arg] > 0) {
        BookSend(2, 0);
    }

    else {
        book[arg] = req->user;
        BookSend(0, arg);
    }
}

int ConfirmBookFind(int isNone) {

    strcpy(errmsg, "Booked the seats ");

    int len;    
    char s[11];
    register uint32_t i, j;

    int flag = 0;

    for(i = 1, j = strlen(errmsg); i <= BOOKMAX; ++i) {
        if((cur_user == book[i] && isNone) || (!book[i] && !isNone)) {
            flag = 1;
            len = u32tos(s, i);
            memcpy(errmsg + j, s, len);
            j += len;

            memcpy(errmsg + j, ", ", 2);
            j += 2;
        }
    }

    if(!flag) {
        strcpy(errmsg, "Did not book any seats.");
    }
    else {
        errmsg[j-2] = '.';
        errmsg[j-1] = 0;
    }
    
    //printf("%s\n", errmsg);
    return 0;
}

void ConfirmBookSend(uint32_t code, uint32_t a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        ConfirmBookFind(a);
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    case 2:
        strcpy(errmsg, "Invalid Argument.");
        break;
    case 3:
        strcpy(errmsg, "user does not match logged in account.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 9;
    }
    
    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    send_response(client_fd, &rep);
}

void ConfirmBook(Request *req) {
    if(cur_user == 0) {
        ConfirmBookSend(1, 0);
    }

    else if(req->user != cur_user) {
        ConfirmBookSend(1, 0);
    }

    else if(! (req->size == 0 || (req->size == 2 && req->value[0] == '0'))) {
        ConfirmBookSend(2, 0);
    }

    else {
        ConfirmBookSend(0, req->size == 0);
    }
}

void CancelBookSend(uint32_t code, uint32_t a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Canceled seat ");
        
        char s[11];
        u32tos(s, a);
        strcat(errmsg, s);
        strcat(errmsg, " .");
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    case 2:
        strcpy(errmsg, "user did not book the specified seat.");
        break;
    case 3:
        strcpy(errmsg, "seat number is out of range.");
        break;
    case 4:
        strcpy(errmsg, "Invalid Argument: Not a positive integer.");
        break;
    case 5:
        strcpy(errmsg, "Invalid Argument: Overflow occured.");
        break;
    case 6:
        strcpy(errmsg, "user does not match logged in account.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 9;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    send_response(client_fd, &rep);
}

void CancelBook(Request *req) {
    if(cur_user == 0) {
        CancelBookSend(1, 0);
        return;
    }

    else if(req->user != cur_user) {
        CancelBookSend(1, 0);
        return;
    }

    uint32_t arg;
    int r;
    if((r = stou32(&arg, (char*) req->value)) > 0) {
        CancelBookSend(3, 0); //r = 0 ~ 2
    }

    else if(arg <= 0 || arg > BOOKMAX) {
        CancelBookSend(3, 0);
    }

    else if(book[arg] != cur_user) {
        CancelBookSend(2, 0);
    }

    else {
        book[arg] = 0;
        BookSend(0, arg);
    }
}

void LogoutSend(uint32_t code) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Logged out successfully.");
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    case 2:
        strcpy(errmsg, "Invalid Argument.");
        break;
    case 3:
        strcpy(errmsg, "user does not match logged in account.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 9;
    }
    
    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    send_response(client_fd, &rep);
}


void Logout(Request *req) {
    if(cur_user == 0) {
        LogoutSend(1);
    }
    else if(cur_user != req->user) {
        LogoutSend(1);
    }
    //else if(req->size > 0) {
    //    LogoutSend(2);
    //}
    else {
        cur_user = 0;
        LogoutSend(0);
    }
}

void Termination(Request *req) {
    Response rep;
    if(req->action != 0 || req->user != 0) {
        rep.code = 1;
        strcpy(errmsg, "not all the values of the fields are 0.");
        rep.data = (uint8_t* ) errmsg;
        rep.size = strlen(errmsg) + 1;
        send_response(client_fd, &rep);
        return;
    }

    if(cur_user) {
        cur_user = 0;
        strcpy(errmsg, "Logged out successfully.\n");
    }
    else errmsg[0] = 0;

    strcat(errmsg, "Connection terminated.");

    rep.code = 0;
    rep.size = strlen(errmsg) + 1;
    rep.data = (uint8_t* ) errmsg;
    send_response(client_fd, &rep);
}

int query(Request *req) {
    if(recv_request(client_fd, req) == -1) {
        printf("Connection was terminated\n");
        return 1;
    }

    //printf("User: %u\nSize: %u\nAction: %u\nValue: %s\n\n", req->user, req->size, req->action, (char*) req->value);

    if(req->user == 0) {
        Termination(req);
        return 0;
    }

    switch(req->action) {
    case 0:
        Termination(req);
        break;
    case 1:
        Login(req);
        break;
    case 2:
        Book(req);
        break;
    case 3:
        ConfirmBook(req);
        break;
    case 4:
        CancelBook(req);
        break;
    case 5:
        Logout(req);
        break;
    default:
        Response rep;
        rep.code = 9;
        rep.size = 0;
        send_response(client_fd, &rep);
        break;
    }

    return 0;
}

int main() {
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(31415);
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    
    if(bind(server_fd, (struct sockaddr*) &server_addr, sizeof(server_addr)) == -1) {
        perror("bind");
        exit(1);
    }
    
    listen(server_fd, 5);
    
    while(1) {
        printf("Server is listening...\n");
        client_fd=accept(server_fd, (struct sockaddr*) &client_addr, &addr_len);
        atexit(handle_exit);

        printf("Connected!\n");
        int r = 0;
        while(!r) {
            Request req;
            memset(&req, 0, sizeof(req));

            r = query(&req);
            if(req.value) free(req.value);
        }

        cur_user = 0;
    }

    handle_exit();
    return 0;
}