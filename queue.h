#ifndef __QUEUE_H__
#define __QUEUE_H__

#include <sys/time.h>
#include <stdio.h>
#include <stdlib.h>
#include "request.h"

typedef struct request_data{
    int connfd;
    struct timeval req_arrival;
    struct timeval req_dispatch;
} requestData;

typedef struct Node {
    requestData data;
    struct Node* next;
} Node;

typedef struct Queue {
    Node* head;
    Node* tail;
} Queue;


Queue *createQueue();

int isEmpty(Queue *q);

void enqueue(Queue *q, requestData data);

requestData dequeue(Queue *q);

requestData pop_last(Queue *q);

void freeQueue(Queue *q);
#endif