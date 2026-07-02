#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "log.h"

// Opaque struct definition
struct Server_Log {
    char* buffer;                // Dynamic buffer to store log entries
    size_t size;                 // Current size of the log
    size_t capacity;             // Capacity of the buffer
    pthread_mutex_t mutex;       // Mutex for synchronization
    pthread_cond_t readers_cond; // Condition variable for readers
    pthread_cond_t writers_cond; // Condition variable for writers
    int active_readers;          // Number of active readers
    int waiting_writers;         // Number of waiting writers
    int active_writers;          // Number of active writers (0 or 1)
};

// Creates a new server log instance
server_log create_log() {
    server_log log = (server_log)malloc(sizeof(struct Server_Log));
    if (!log) return NULL;

    log->buffer = (char*)malloc(1024); // Initial capacity
    if (!log->buffer) {
        free(log);
        return NULL;
    }

    log->size = 0;
    log->capacity = 1024;
    pthread_mutex_init(&log->mutex, NULL);
    pthread_cond_init(&log->readers_cond, NULL);
    pthread_cond_init(&log->writers_cond, NULL);
    log->active_readers = 0;
    log->waiting_writers = 0;
    log->active_writers = 0;

    return log;
}

// Destroys and frees the log
void destroy_log(server_log log) {
    if (!log) return;

    free(log->buffer);
    pthread_mutex_destroy(&log->mutex);
    pthread_cond_destroy(&log->readers_cond);
    pthread_cond_destroy(&log->writers_cond);
    free(log);
}

// Appends a new entry to the log
void add_to_log(server_log log, const char* data, int data_len) {
    if (!log || !data || data_len <= 0) return;

    pthread_mutex_lock(&log->mutex);

    // Wait until no active readers or writers
    while (log->active_readers > 0 || log->active_writers > 0) {
        log->waiting_writers++;
        pthread_cond_wait(&log->writers_cond, &log->mutex);
        log->waiting_writers--;
    }

    // Mark writer as active
    log->active_writers = 1;

    // Ensure enough capacity in the buffer
    while (log->size + data_len >= log->capacity) {
        size_t new_capacity = log->capacity * 2;
        char* new_buffer = (char*)realloc(log->buffer, new_capacity);
        if (!new_buffer) {
            perror("realloc");
            log->active_writers = 0;
            pthread_cond_signal(&log->writers_cond);
            pthread_cond_broadcast(&log->readers_cond);
            pthread_mutex_unlock(&log->mutex);
            return; // Allocation failed
        }
        log->buffer = new_buffer;
        log->capacity = new_capacity;
    }

    // Append the data to the buffer
    memcpy(log->buffer + log->size, data, data_len);
    log->size += data_len;

    // Mark writer as inactive
    log->active_writers = 0;

    // Signal waiting readers and writers
    pthread_cond_signal(&log->writers_cond);
    if (log->waiting_writers == 0)
        pthread_cond_broadcast(&log->readers_cond);

    pthread_mutex_unlock(&log->mutex);
}

// Returns the log contents as a string
int get_log(server_log log, char** dst) {
    if (!log || !dst) return -1;

    pthread_mutex_lock(&log->mutex);

    // Wait until no active writers
    while (log->active_writers > 0 || log->waiting_writers > 0) {
        pthread_cond_wait(&log->readers_cond, &log->mutex);
    }

    // Increment active readers
    log->active_readers++;

    pthread_mutex_unlock(&log->mutex);

    // Copy the log contents
    *dst = (char*)malloc(log->size + 1);
    if (!*dst) {
        pthread_mutex_lock(&log->mutex);
        log->active_readers--;
        if (log->active_readers == 0) {
            pthread_cond_signal(&log->writers_cond);
        }
        pthread_mutex_unlock(&log->mutex);
        return -1;
    }

    memcpy(*dst, log->buffer, log->size);
    (*dst)[log->size] = '\0'; // Null-terminate the string

    pthread_mutex_lock(&log->mutex);

    // Decrement active readers
    log->active_readers--;
    if (log->active_readers == 0) {
        pthread_cond_signal(&log->writers_cond);
    }

    pthread_mutex_unlock(&log->mutex);

    return log->size;
}