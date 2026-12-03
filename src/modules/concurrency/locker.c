#include "concurrency/locker.h"
#include "utils/xerrori.h"

void locker_init(locker *locker, int node_count)
{
    locker->busy = xcalloc(node_count, sizeof(*locker->busy));
    xpthread_mutex_init(&locker->mutex, NULL, __LINE__, __FILE__);
    xpthread_cond_init(&locker->component_is_free, NULL, __LINE__, __FILE__);
}

locked_component_ids locker_lock(locker *locker, const int *cCon, int u, int v)
{
    xpthread_mutex_lock(&locker->mutex, __LINE__, __FILE__);

    locked_component_ids locked_components = {cCon[u], cCon[v]};
    while (locker->busy[locked_components.u] || locker->busy[locked_components.v])
    {
        xpthread_cond_wait(&locker->component_is_free, &locker->mutex, __LINE__, __FILE__);
        locked_components = (locked_component_ids){cCon[u], cCon[v]};
    }

    locker->busy[locked_components.u] = true;
    if (locked_components.v != locked_components.u)
    {
        locker->busy[locked_components.v] = true;
    }
    xpthread_mutex_unlock(&locker->mutex, __LINE__, __FILE__);
    return locked_components;
}

void locker_unlock(locker *locker, const int *cCon, int u, int v, locked_component_ids locked_components)
{
    xpthread_mutex_lock(&locker->mutex, __LINE__, __FILE__);

    // Una fusione può far sparire un ID, una divisione può crearne uno nuovo.
    locker->busy[locked_components.u] = false;
    locker->busy[locked_components.v] = false;
    locker->busy[cCon[u]] = false;
    locker->busy[cCon[v]] = false;
    xpthread_cond_broadcast(&locker->component_is_free, __LINE__, __FILE__);

    xpthread_mutex_unlock(&locker->mutex, __LINE__, __FILE__);
}

void locker_destroy(locker *locker)
{
    xpthread_cond_destroy(&locker->component_is_free, __LINE__, __FILE__);
    xpthread_mutex_destroy(&locker->mutex, __LINE__, __FILE__);
    free(locker->busy);
}
