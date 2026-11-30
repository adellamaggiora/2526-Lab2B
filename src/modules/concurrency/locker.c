#include "concurrency/locker.h"
#include <assert.h>

static void write_index(
    pthread_mutex_t *mutex,
    pthread_cond_t *cond,
    bool *busy,
    const int list_length,
    const int index,
    const bool is_locked)
{

    assert(index >= 0 && index < list_length);

    pthread_mutex_lock(mutex);

    if (is_locked)
    {
        while (busy[index])
        {
            pthread_cond_wait(cond, mutex);
        }
    }

    busy[index] = is_locked;

    if (!is_locked)
    {
        pthread_cond_broadcast(cond);
    }

    pthread_mutex_unlock(mutex);
}

// serve a garantire che ogni indice del locker
// sia prenotato da un solo thread alla volta

// una funzione che prende una lista di booleani
// e può lockare l'indice solo se acquisisce il mutex
void lock_index(pthread_mutex_t *mutex, pthread_cond_t *cond, bool *busy, int list_length, int index_locked)
{
    write_index(mutex, cond, busy, list_length, index_locked, true);
}

void unlock_index(pthread_mutex_t *mutex, pthread_cond_t *cond, bool *busy, int list_length, int index_locked)
{
    write_index(mutex, cond, busy, list_length, index_locked, false);
}
