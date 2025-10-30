//#include "header.h"

typedef struct{
    uint32_t user;
    uint32_t size;
    uint8_t action;
    uint8_t *value;
} Request;

typedef struct{
    uint32_t code;
    uint32_t size;
    uint8_t *data;
} Response;

void send_request(int fd, Request* request) {
    size_t total_size = sizeof(request->user) + sizeof(request->action) + sizeof(request->size) + request->size;
    uint8_t *buffer = malloc(total_size);
    
    memset(buffer, 0, total_size);

    memcpy(buffer, &(request->user), sizeof(request->user));
    memcpy(buffer + sizeof(request->user), &(request->action), sizeof(request->action));
    memcpy(buffer + sizeof(request->user) + sizeof(request->action), &(request->size), sizeof(request->size));
    memcpy(buffer + sizeof(request->user) + sizeof(request->action) + sizeof(request->size), request->value, request->size);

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
        req->value = NULL;
        return 0;
    }

    req->value = (uint8_t*) malloc(req->size);

    if(read(fd, req->value, req->size) == 0) {
        if(req->value) free(req->value);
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