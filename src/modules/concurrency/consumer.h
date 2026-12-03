#ifndef CONSUMER_H
#define CONSUMER_H

#include "concurrency/bounded_buffer.h"

// La stessa struttura viene condivisa da tutti i consumatori.
typedef struct consumer_params {
    bounded_buffer *buffer;
    grafo *graph;
} consumer_params;

void *consume_operations(void *arg);

#endif
