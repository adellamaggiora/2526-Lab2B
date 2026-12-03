#ifndef LOCKER_H
#define LOCKER_H

#include <pthread.h>
#include <stdbool.h>


typedef struct locker {
    bool *busy;
    pthread_mutex_t mutex;
    pthread_cond_t component_is_free;
} locker;

typedef struct locked_component_ids {
    int u;
    int v;
} locked_component_ids;


void locker_init(locker *locker, int node_count);
locked_component_ids locker_lock(locker *locker, const int *cCon, int u, int v);
void locker_unlock(locker *locker, const int *cCon, int u, int v, locked_component_ids locked_components);

// Da chiamare dopo le join: libera le risorse interne, non la struct.
void locker_destroy(locker *locker);

#endif
