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
#include <signal.h>

//#define PORT 31415
#define MAX_CLIENTS 2048
#define THREAD_POOL_SIZE 1024
//#define BUFFER_SIZE 1024
#define MSGMAX 2048
#define BOOKMAX 256

/* For Login Hash */
#define MEMORY_USAGE 512
#define SALT_SIZE 16
#define HASH_SIZE 32
#define HASHED_PASSWORD_SIZE 128
#define TMPMAX 200
#define READMAX 1048576

int Terminate = 0;

char errmsg[MSGMAX];
uint32_t *curLogin;
uint32_t book[BOOKMAX+1];

pthread_mutex_t book_lock[BOOKMAX+1], login_lock;
pthread_cond_t login_cond;

pthread_mutex_t queue_lock;
pthread_cond_t queue_cond;

pthread_mutex_t send_lock, recv_lock;

int server_fd;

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

/* string to uint32. Check nonNumber and Overflow */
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

/* Login Check */
typedef struct LoginNode {
    uint32_t userID;
    struct LoginNode* left;
    struct LoginNode* right;
} LoginNode;

LoginNode* curLoginRoot = NULL;
int curLoginNum = 0;

LoginNode* createNode(uint32_t userID) {
    LoginNode* newNode = (LoginNode*)malloc(sizeof(LoginNode));
    newNode->userID = userID;
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}

LoginNode* insertNode(LoginNode* root, uint32_t userID) {
    if (root == NULL) {
        return createNode(userID);
    }
    if (userID < root->userID) {
        root->left = insertNode(root->left, userID);
    } else if (userID > root->userID) {
        root->right = insertNode(root->right, userID);
    }
    return root;
}

LoginNode* minValueNode(LoginNode* node) {
    LoginNode* current = node;
    while (current && current->left != NULL) {
        current = current->left;
    }
    return current;
}

LoginNode* deleteNode(LoginNode* root, uint32_t userID) {
    if (root == NULL) {
        return root;
    }
    if (userID < root->userID) {
        root->left = deleteNode(root->left, userID);
    } else if (userID > root->userID) {
        root->right = deleteNode(root->right, userID);
    } else {
        if (root->left == NULL) {
            LoginNode* temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            LoginNode* temp = root->left;
            free(root);
            return temp;
        }
        LoginNode* temp = minValueNode(root->right);
        root->userID = temp->userID;
        root->right = deleteNode(root->right, temp->userID);
    }
    return root;
}

void deleteTree(LoginNode* root) {
    if (root == NULL) return;
    deleteTree(root->left);
    deleteTree(root->right);

    free(root);
}

int isLoggedIn(LoginNode* root, uint32_t userID) {
    if (root == NULL) {
        return 0;
    }
    if (userID == root->userID) {
        return 1;
    } else if (userID < root->userID) {
        return isLoggedIn(root->left, userID);
    } else {
        return isLoggedIn(root->right, userID);
    }
}

void addLogin(uint32_t userID) {
    pthread_mutex_lock(&login_lock);
    //while(curLoginNum >= MAX_CLIENTS) {
        //pthread_cond_wait(&login_cond, &login_lock);
    //}
    curLoginRoot = insertNode(curLoginRoot, userID);
    pthread_mutex_unlock(&login_lock);
    ++curLoginNum;
}

void rmvLogin(uint32_t userID) {
    pthread_mutex_lock(&login_lock);
    curLoginRoot = deleteNode(curLoginRoot, userID);
    //pthread_cond_signal(&login_cond);
    pthread_mutex_unlock(&login_lock);
    --curLoginNum;
}

int cntLogin(uint32_t userID) {
    pthread_mutex_lock(&login_lock);
    int ret = isLoggedIn(curLoginRoot, userID);
    pthread_mutex_unlock(&login_lock);
    return ret;
}

void deleteAllNodes() {
    deleteTree(curLoginRoot);
    curLoginRoot = NULL;
}


/* Action 0: Termination */
void TerminationSend(int client_fd, uint32_t code, int a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        if(a) strcpy(errmsg, "Logged out successfully.\nConnection terminated.");
        else strcpy(errmsg, "Connection terminated.");
        break;
    case 1:
        strcpy(errmsg, "not all the values of the fields are 0.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

int Termination(int client_fd, uint32_t userID, Request *req) {
    if(req->action != 0 || req->size != 2 || req->data[0] != '0') {
        TerminationSend(client_fd, 1, 0);
        return 1;
    }

    int a = 0;
    if(userID) {
        rmvLogin(userID);
        a = 1;
    }

    TerminationSend(client_fd, 0, a);
    return 0;
}

/* Action 1 : Login */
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
        return 8;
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

void LoginSend(int client_fd, uint32_t code) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Logged in successfully.");
        break;
    case 1:
        strcpy(errmsg, "user is active.");
        break;
    case 2:
        strcpy(errmsg, "client is active.");
        break;
    case 3:
        strcpy(errmsg, "password is incorrect.");
        break;
    case 9:
        strcpy(errmsg, "Command Error: Argument exists less than expected.");
        break;
    case 8:
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

uint32_t Login(int client_fd, uint32_t userID, Request *req) {
    if(req->size == 0) {
        LoginSend(client_fd, 9);
        return 0;
    }

    else if(userID > 0) {
        LoginSend(client_fd, 1);
        return 0;
    }

    else if(cntLogin(req->user)) {
        LoginSend(client_fd, 2);
        return 0;
    }

    if(find_user(req->user, (char*) req->data, req->size) == 0) {
        addLogin(req->user);
        LoginSend(client_fd, 0);
        return req->user;
    }
    else {
        LoginSend(client_fd, 3);
        return 0;
    }
}

/* Action 2 : Book */

void BookSend(int client_fd, uint32_t code, uint32_t a) {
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
    case 9:
        strcpy(errmsg, "Command Error: Argument exists less than expected.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

void Book(int client_fd, uint32_t userID, Request *req) {
    if(req->size == 0) {
        BookSend(client_fd, 9, 0);
        return;
    }

    else if(userID != req->user) {
        BookSend(client_fd, 1, 0);
        return;
    }

    uint32_t arg;
    if(stou32(&arg, (char*) req->data) > 0) {
        BookSend(client_fd, 3, 0);
    }

    else if(arg <= 0 || arg > BOOKMAX) {
        BookSend(client_fd, 3, 0);
    }

    else {
        pthread_mutex_lock(&book_lock[arg]);
        if(book[arg] > 0) {
            BookSend(client_fd, 2, 0);
        }

        else {
            book[arg] = req->user;
            BookSend(client_fd, 0, arg);
        }
        pthread_mutex_unlock(&book_lock[arg]);
    }
}

/* Action 3: Confirm Booking */

int ConfirmBookFind(uint32_t userID, int isNone) {

    strcpy(errmsg, "Booked the seats ");

    int len;    
    char s[11];
    register uint32_t i, j;

    int flag = 0;

    for(i = 1, j = strlen(errmsg); i <= BOOKMAX; ++i) {
        if((userID == book[i] && isNone) || (!book[i] && !isNone)) {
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

void ConfirmBookSend(int client_fd, uint32_t userID, uint32_t code, uint32_t a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        ConfirmBookFind(userID, a);
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    case 9:
        strcpy(errmsg, "Command Error: Argument is invalid.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }
    
    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

void ConfirmBook(int client_fd, uint32_t userID, Request *req) {
    if(userID == 0 || req->user != userID) {
        ConfirmBookSend(client_fd, userID, 1, 0);
    }

    else if(! (req->size == 0 || (req->size == 2 && req->data[0] == '0'))) {
        ConfirmBookSend(client_fd, userID, 9, 0);
    }

    else {
        ConfirmBookSend(client_fd, userID, 0, req->size == 0);
    }
}

/* Action 4: Cancel Booking */

void CancelBookSend(int client_fd, uint32_t code, uint32_t a) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Canceled seat number ");
        
        char s[11];
        u32tos(s, a);
        strcat(errmsg, s);
        strcat(errmsg, ".");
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
    case 9:
        strcpy(errmsg, "Command Error: Argument exists less than expected.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }

    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

void CancelBook(int client_fd, uint32_t userID, Request *req) {
    if(req->size == 0) {
        CancelBookSend(client_fd, 9, 0);
        return;
    }
    else if(userID == 0 || req->user != userID) {
        CancelBookSend(client_fd, 1, 0);
        return;
    }

    uint32_t arg;
    int r;
    if((r = stou32(&arg, (char*) req->data)) > 0) {
        CancelBookSend(client_fd, 3, 0);
    }

    else if(arg <= 0 || arg > BOOKMAX) {
        CancelBookSend(client_fd, 3, 0);
    }

    else {
        pthread_mutex_lock(&book_lock[arg]);
        if(book[arg] != userID) {
            CancelBookSend(client_fd, 2, 0);
        }

        else {
            book[arg] = 0;
            CancelBookSend(client_fd, 0, arg);
        }
        pthread_mutex_unlock(&book_lock[arg]);
    }
}

/* Action 5: Logout */

void LogoutSend(int client_fd, uint32_t code) {
    Response rep;
    rep.code = code;

    switch(code) {
    case 0:
        strcpy(errmsg, "Logged out successfully.");
        break;
    case 1:
        strcpy(errmsg, "user is not logged in.");
        break;
    default:
        strcpy(errmsg, "unknown error.");
        rep.code = 8;
    }
    
    rep.data = (uint8_t*) errmsg;
    rep.size = strlen(errmsg) + 1;
    pthread_mutex_lock(&send_lock);
    send_response(client_fd, &rep);
    pthread_mutex_unlock(&send_lock);
}

uint32_t Logout(int client_fd, uint32_t userID, Request *req) {
    if(userID == 0 || userID != req->user) {
        LogoutSend(client_fd, 1);
        return userID;
    }

    else {
        rmvLogin(userID);
        LogoutSend(client_fd, 0);
        return 0;
    }
}


/* Main Query */

typedef struct LinkedList {
    int client_fd;
    struct LinkedList* next;
} LinkedList;

LinkedList* RootQueue;
LinkedList* EndQueue;

void insertLinked(int client_fd) {
    LinkedList* now = (LinkedList*) malloc(sizeof(LinkedList));
    now->client_fd = client_fd;
    now->next = NULL;

    if(RootQueue == NULL) {
        RootQueue = now;
    }
    else {
        EndQueue->next = now;
    }

    EndQueue = now;
}

int popLinked() {
    if(RootQueue == NULL) return -1;
    int ret = RootQueue->client_fd;

    LinkedList* next = RootQueue->next;
    free(RootQueue);
    RootQueue = next;
    if(RootQueue == NULL) EndQueue = NULL;
    return ret;
}

void deleteLinked() {
    while(RootQueue) {
        popLinked();
    }
}

void *handle_client(void *arg) {
    uint32_t userID = 0, tmp;
    int client_fd;

    while (1) {
        pthread_mutex_lock(&queue_lock);
        while(!Terminate && !RootQueue) {
            pthread_cond_wait(&queue_cond, &queue_lock);
        }

        if(Terminate) {
            pthread_mutex_unlock(&queue_lock);
            return NULL;
        }

        client_fd = popLinked();
        userID = 0;
        pthread_mutex_unlock(&queue_lock);

        printf("Connection accpted\n");

        while (1) {
            Request req;
            if(recv_request(client_fd, &req) == -1) {
                if(userID) {
                    //pthread_mutex_lock(&login_lock);
                    rmvLogin(userID);
                    //pthread_mutex_unlock(&login_lock);
                }
                //if(req.data) free(req.data);
                fprintf(stderr, "Connection was terminated\n");
                break;
            }

            if(req.user == 0) {
                if(!Termination(client_fd, userID, &req)) {
                    if(req.data) free(req.data);
                    fprintf(stdout, "Connection was terminated\n");
                    break;
                }
                else {
                    if(req.data) free(req.data);
                    continue;
                }
            }

            switch(req.action) {
            case 1:
                //pthread_mutex_lock(&login_lock);
                tmp = Login(client_fd, userID, &req);
                if(tmp != 0) userID = tmp;
                //pthread_mutex_unlock(&login_lock);
                break;
            case 2:
                Book(client_fd, userID, &req);
                break;
            case 3:
                ConfirmBook(client_fd, userID, &req);
                break;
            case 4:
                CancelBook(client_fd, userID, &req);
                break;
            case 5:
                //pthread_mutex_lock(&login_lock);
                tmp = Logout(client_fd, userID, &req);
                if(tmp == 0) userID = tmp;
                //pthread_mutex_unlock(&login_lock);
                break;
            default:
                Response rep;
                rep.code = 10;
                rep.size = 0;
                pthread_mutex_lock(&send_lock);
                send_response(client_fd, &rep);
                pthread_mutex_unlock(&send_lock);
                break;
            }

            if(req.data) free(req.data);
        }

        close(client_fd);
    }
    
    return NULL;
}



void handle_exit() {
    Terminate = 1;
    for(int i = 0; i < THREAD_POOL_SIZE; ++i) {
        pthread_cond_signal(&queue_cond);
    }
    close(server_fd);
    for(int i = 0; i <= BOOKMAX; ++i) {
        pthread_mutex_destroy(&book_lock[i]);
    }
    pthread_mutex_destroy(&login_lock);
    pthread_cond_destroy(&login_cond);
    pthread_mutex_destroy(&queue_lock);
    pthread_cond_destroy(&queue_cond);
    pthread_mutex_destroy(&send_lock);
    pthread_mutex_destroy(&recv_lock);
    if(curLogin) free(curLogin);
    deleteAllNodes();
    deleteLinked();

    printf("Server shutting down...\n");
    exit(0);
}

int main(int argc, char* argv[]) {
    uint32_t port;
    if(argc != 2 || stou32(&port, argv[1])) {
        fprintf(stderr, "./pa3_server port\n");
        return 1;
    }

    struct sigaction sa;
    sa.sa_handler = handle_exit;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Error: cannot handle SIGINT");
        exit(1);
    }

    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size = sizeof(client_addr);
    
    for(int i = 0; i <= BOOKMAX; ++i) {
        pthread_mutex_init(&book_lock[i], NULL);
    }
    pthread_mutex_init(&login_lock, NULL);
    pthread_cond_init(&login_cond, NULL);
    pthread_mutex_init(&queue_lock, NULL);
    pthread_cond_init(&queue_cond, NULL);
    pthread_mutex_init(&send_lock, NULL);
    pthread_mutex_init(&recv_lock, NULL);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Could not create socket");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = htons(INADDR_ANY);


    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }

    listen(server_fd, MAX_CLIENTS);

    curLogin = (uint32_t*) malloc(sizeof(uint32_t) * MAX_CLIENTS);

    pthread_t thread_pool[THREAD_POOL_SIZE];
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        if(pthread_create(&thread_pool[i], NULL, handle_client, NULL) < 0) {
            printf("%d\n", i);
        }
        //pthread_detach(thread_pool[i]);
    }
    
    printf("Server listening on port %d\n", port);
    while (1) {
        addr_size = sizeof(struct sockaddr_in);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_size);
        if (client_fd < 0) {
            perror("Accept failed");
            continue;
        }

        pthread_mutex_lock(&queue_lock);
        insertLinked(client_fd);
        pthread_cond_signal(&queue_cond);
        pthread_mutex_unlock(&queue_lock);
        /*printf("Connection accepted\n");

        int *pclient_fd = (int*) malloc(sizeof(int));
        *pclient_fd = client_fd;

        if (pthread_create(&thread_id, NULL, handle_client, (void*) pclient_fd) < 0) {
            perror("Could not create thread");
            
            return 1;
        }

        pthread_detach(thread_id); // Detach the thread to avoid memory leak*/
    }

    Terminate = 1;
    for(int i = 0; i < THREAD_POOL_SIZE; ++i) {
        pthread_cond_signal(&queue_cond);
    }
    close(server_fd);
    for(int i = 0; i <= BOOKMAX; ++i) {
        pthread_mutex_destroy(&book_lock[i]);
    }
    pthread_mutex_destroy(&login_lock);
    pthread_cond_destroy(&login_cond);
    pthread_mutex_destroy(&queue_lock);
    pthread_cond_destroy(&queue_cond);
    pthread_mutex_destroy(&send_lock);
    pthread_mutex_destroy(&recv_lock);
    if(curLogin) free(curLogin);
    deleteAllNodes();
    deleteLinked();

    return 0;
}
