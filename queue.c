#include "queue.h"


Queue* createQueue() {
    Queue* q = (Queue*)malloc(sizeof(Queue));
    q->head = q->tail = NULL;
    return q;
}

// Function to check if the queue is empty
int isEmpty(Queue* q) {
    return q->head == NULL;
}

// Function to add an element to the queue (enqueue)
void enqueue(Queue* q, requestData data) {
    Node* temp = (Node*)malloc(sizeof(Node));
    temp->data = data;
    temp->next = NULL;
    
    // If the queue is empty, new node is both the head and tail
    if (isEmpty(q)) {
        q->head = q->tail = temp;
        //shouldn't reach here.
        return;
    }
    
    // Add the new node to the end of the queue and update the tail
    q->tail->next = temp;
    q->tail = temp;
}

// Function to remove an element from the queue (dequeue)
requestData dequeue(Queue* q) {
    if (isEmpty(q)) {
        printf("Queue is empty\n");
        //shouldn't reach here. 
    }
    
    // Remove the head node from the queue and update the head
    Node* temp = q->head;
    requestData data = temp->data;
    q->head = q->head->next;
    
    // If the queue is empty after the dequeue operation, update tail to NULL
    if (q->head == NULL) {
        q->tail = NULL;
    }
    
    free(temp);
    return data;
}

requestData pop_last(Queue* q) {
    if (isEmpty(q)) {
        printf("Queue is empty\n");
        //shouldn't reach here. 
    }
    
    // Remove the head node from the queue and update the head
    Node* temp = q->head;
    Node *prev = NULL;

    while(temp->next != NULL){
        prev = temp;
        temp = temp->next;
    }
    requestData data = temp->data;
    if(prev != NULL){
        prev->next = NULL;
    }
    q->tail = prev;

    
    // If the queue is empty after the dequeue operation, update tail to NULL
    if (q->tail == NULL) {
        q->head = NULL;
    }
    
    free(temp);
    return data;
}

// Function to free all nodes in the queue and the queue itself
void freeQueue(Queue* q) {
    Node* temp;
    while (q->head != NULL) {
        temp = q->head;
        q->head = q->head->next;
        free(temp);
    }
    free(q);
}