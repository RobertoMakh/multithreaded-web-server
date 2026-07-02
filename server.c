#include "segel.h"
#include "request.h"
#include "log.h"
#include "queue.h"

//
// server.c: A very, very simple web server
//
// To run:
//  ./server <portnum (above 2000)>
//
// Repeatedly handles HTTP requests sent to this port number.
// Most of the work is done within routines written in request.c
//

pthread_mutex_t lock;
pthread_cond_t  cv_not_empty;
pthread_cond_t  cv_not_full;

static int    queue_size_limit;   // argv[3]
static int    num_waiting = 0;    // requests in queue
static int    num_running = 0;    // requests held by workers

static Queue *req_q;              // bounded FIFO shared by all threads
static server_log s_log;          // global Book

typedef struct {
    int        id;   // 1..N
} thread_arg_t;

// Parses command-line arguments
void getargs(int *port, int *threads_num, int *queue_size, int argc, char *argv[]){
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]); //check back
        exit(1);
    }
    *port = atoi(argv[1]);
    *threads_num = atoi(argv[2]);
    *queue_size = atoi(argv[3]);
    if(*port < 1024 || *threads_num <= 0 || *queue_size <= 0){
        exit(1);
    }
}
// TODO: HW3 — Initialize thread pool and request queue
// This server currently handles all requests in the main thread.
// You must implement a thread pool (fixed number of worker threads)
// that process requests from a synchronized queue.

static void timeval_sub(struct timeval *dst, const struct timeval *a, const struct timeval *b) {
    dst->tv_sec  = a->tv_sec  - b->tv_sec;
    dst->tv_usec = a->tv_usec - b->tv_usec;
    if (dst->tv_usec < 0) {
        dst->tv_sec--;
        dst->tv_usec += 1000000;
    }
}

void *thread_func (void* varg) {
    thread_arg_t *targ = (thread_arg_t *)varg;

    threads_stats t = (threads_stats)malloc(sizeof(struct Threads_stats));
    t->id = targ->id;
    t->stat_req = t->dynm_req = t->post_req = t->total_req = 0;
    free(targ);

    while(1) {
        pthread_mutex_lock(&lock);
        while (num_waiting == 0)
            pthread_cond_wait(&cv_not_empty, &lock);

        requestData rd = dequeue(req_q);        

        gettimeofday(&rd.req_dispatch, NULL);
        timeval_sub(&rd.req_dispatch, &rd.req_dispatch, &rd.req_arrival);
        num_waiting--; num_running++;

        //pthread_cond_signal(&cv_not_full);
        pthread_mutex_unlock(&lock);

        requestHandle(rd.connfd, rd.req_arrival, rd.req_dispatch, t, s_log);
        Close(rd.connfd);

        pthread_mutex_lock(&lock);
        num_running--;
        pthread_cond_signal(&cv_not_full);
        pthread_mutex_unlock(&lock);
    }
    free(t);
}

int main(int argc, char *argv[])
{
// Create the global server log
    s_log = create_log();
//

    int listenfd, connfd, port, clientlen;
    struct sockaddr_in clientaddr;

    int threads_num;

//parse:
    getargs(&port, &threads_num, &queue_size_limit, argc, argv);
//

//init:
    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cv_not_full, NULL);
    pthread_cond_init(&cv_not_empty, NULL);
    req_q = createQueue();
//

//create worker threads:
    pthread_t *tid = malloc(sizeof(pthread_t) * threads_num);
    for (int i = 0; i < threads_num; i++) {
        thread_arg_t *ta = malloc(sizeof(thread_arg_t));
        ta->id = i + 1;
        int ret = pthread_create(&tid[i], NULL, thread_func, ta);
        if(ret != 0){
            printf("failed to initialize thread");
            return 0;
        }
        pthread_detach(tid[i]);
    }
//

    listenfd = Open_listenfd(port);
    while (1) {
        clientlen = sizeof(clientaddr);
        connfd = Accept(listenfd, (SA *)&clientaddr, (socklen_t *) &clientlen);

        // TODO: HW3 — Record the request arrival time here

        struct timeval current_time;
        gettimeofday(&current_time, NULL);

        requestData curr_req;
        curr_req.connfd = connfd;
        curr_req.req_arrival = current_time;

        pthread_mutex_lock(&lock);

        while ((num_waiting + num_running) == queue_size_limit)
            pthread_cond_wait(&cv_not_full, &lock);

        enqueue(req_q, curr_req);
        num_waiting++;
        pthread_cond_signal(&cv_not_empty);

        pthread_mutex_unlock(&lock);

    }

    // Clean up the server log before exiting
    destroy_log(s_log);

    // TODO: HW3 — Add cleanup code for thread pool and queue

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cv_not_full);
    pthread_cond_destroy(&cv_not_empty);
    free(tid);
}