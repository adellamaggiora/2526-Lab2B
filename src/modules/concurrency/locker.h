#ifndef LOCKER_H
#define LOCKER_H

#include <pthread.h>
#include <stdbool.h>


typedef struct locker {
    bool *locker;
    int locker_length;
    pthread_mutex_t lock;
    pthread_cond_t locker_is_free;
} locker;

void locker_lock(locker *locker, int locker_index);

void locker_unlock(locker *locker, int locker_index);

#endif
