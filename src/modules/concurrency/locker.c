#include "concurrency/locker.h"
#include <assert.h>
#include <stdlib.h>
#include "utils/xerrori.h"


static void write_index(
    locker *locker,
    const int bucket_index,
    const bool bucket_value)
{

    assert(locker != NULL);
    assert(locker->buckets != NULL);
    assert(bucket_index >= 0 && bucket_index < locker->buckets_length);

    xpthread_mutex_lock(locker->lock, __LINE__, __FILE__);

    if (bucket_value == true)
    {
        // finchè il locker è occupato rimango in attesa senza busy waiting (cv)
        while (locker->buckets[bucket_index] == true)
        {
            xpthread_cond_wait(locker->bucket_is_free, locker->lock, __LINE__, __FILE__);
        }
    }

    locker->buckets[bucket_index] = bucket_value;

    // se è libero allora faccio il broadcast
    if (locker->buckets[bucket_index] == false)
    {
        xpthread_cond_broadcast(locker->bucket_is_free, __LINE__, __FILE__);
    }

    xpthread_mutex_unlock(locker->lock, __LINE__, __FILE__);
}

// serve a garantire che ogni indice del locker
// sia prenotato da un solo thread alla volta

// una funzione che prende una lista di booleani
// e può lockare l'indice solo se acquisisce il mutex
void locker_lock(locker *locker, int bucket_index)
{
    write_index(locker, bucket_index, true);
}

void locker_unlock(locker *locker, int bucket_index)
{
    write_index(locker, bucket_index, false);
}

void locker_destroy(locker *locker)
{
    assert(locker != NULL);

    xpthread_cond_destroy(locker->bucket_is_free, __LINE__, __FILE__);
    xpthread_mutex_destroy(locker->lock, __LINE__, __FILE__);
    free(locker->buckets);
    locker->buckets = NULL;
    locker->buckets_length = 0;
}
