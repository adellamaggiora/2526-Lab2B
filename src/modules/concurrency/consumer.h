#ifndef CONSUMER_H
#define CONSUMER_H

#include "concurrency/bounded_buffer.h"
#include "locker.h"

// La stessa struttura viene condivisa da tutti i consumatori.
typedef struct consumer_params {
    bounded_buffer *buffer;
    grafo *graph;
    locker *locker;
} consumer_params;

void *consume_operations(void *arg);

#endif
