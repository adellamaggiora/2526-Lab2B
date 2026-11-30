#include "concurrency/locker.h"
#include <assert.h>
#include "utils/xerrori.h"


static void write_index(
    locker *locker,
    const int locker_index,
    const bool locker_value)
{

    assert(locker != NULL);
    assert(locker->locker != NULL);
    assert(locker_index >= 0 && locker_index < locker->locker_length);

    xpthread_mutex_lock(&locker->lock, __LINE__, __FILE__);

    if (locker_value == true)
    {
        // finchè il locker è occupato rimango in attesa senza busy waiting (cv)
        while (locker->locker[locker_index] == true)
        {
            xpthread_cond_wait(&locker->locker_is_free, &locker->lock, __LINE__, __FILE__);
        }
    }

    locker->locker[locker_index] = locker_value;

    // se è libero allora faccio il broadcast
    if (locker->locker[locker_index] == false)
    {
        xpthread_cond_broadcast(&locker->locker_is_free, __LINE__, __FILE__);
    }

    xpthread_mutex_unlock(&locker->lock, __LINE__, __FILE__);
}

// serve a garantire che ogni indice del locker
// sia prenotato da un solo thread alla volta

// una funzione che prende una lista di booleani
// e può lockare l'indice solo se acquisisce il mutex
void locker_lock(locker *locker, int locker_index)
{
    write_index(locker, locker_index, true);
}

void locker_unlock(locker *locker, int locker_index)
{
    write_index(locker, locker_index, false);
}
