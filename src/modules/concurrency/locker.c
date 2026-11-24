#include <pthread.h>
#include <stdbool.h>
#include <assert.h>

static void write_index(
    const pthread_mutex_t *mutex,
    bool *busy,
    const int list_length,
    const int index,
    const bool is_locked)
{

    assert(index >= 0 && index < list_length);

    pthread_mutex_lock(mutex);

    busy[index] = is_locked;

    pthread_mutex_unlock(mutex);
}

// serve a garantire che ogni indice del locker
// sia prenotato da un solo thread alla volta

// una funzione che prende una lista di booleani
// e può lockare l'indice solo se acquisisce il mutex
void lock_index(pthread_mutex_t *mutex, bool *busy, int list_length, int index_locked)
{
    write_index(mutex, busy, list_length, index_locked, true);
}

void unlock_index(pthread_mutex_t *mutex, bool *busy, int list_length, int index_locked)
{
    write_index(mutex, busy, list_length, index_locked, false);
}