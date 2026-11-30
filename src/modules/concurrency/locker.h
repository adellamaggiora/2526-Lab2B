#ifndef LOCKER_H
#define LOCKER_H

#include <pthread.h>
#include <stdbool.h>


typedef struct locker {
    bool *buckets;
    int buckets_length;
    pthread_mutex_t *lock;
    pthread_cond_t *bucket_is_free;
} locker;

void locker_lock(locker *locker, int bucket_index);

void locker_unlock(locker *locker, int bucket_index);

// Da chiamare dopo le join: libera le risorse interne, non la struct.
void locker_destroy(locker *locker);

#endif
