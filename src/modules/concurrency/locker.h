#ifndef LOCKER_H
#define LOCKER_H

#include <pthread.h>
#include <stdbool.h>

// mutex e cond devono essere inizializzati e condivisi da tutti gli utenti di busy.
// busy deve essere inizializzato a false prima di avviare i thread.
void lock_index(pthread_mutex_t *mutex, pthread_cond_t *cond, bool *busy, int list_length, int index_locked);

void unlock_index(pthread_mutex_t *mutex, pthread_cond_t *cond, bool *busy, int list_length, int index_locked);
#endif
