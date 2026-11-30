#include "concurrency/consumer.h"
#include "utils/xerrori.h"
#include <stddef.h>
#include <locker.h>
#include <hash.h>
#include "utils/xerrori.h"

void *consume_operations(void *arg)
{
    consumer_params *params = arg;
    grafo *graph = params->graph;

    // serve un mutex per accedere al locker degli indici
    // (un solo mutex mi protegge tutti gli indici)
    pthread_mutex_t locker_mutex = PTHREAD_MUTEX_INITIALIZER;
    xpthread_mutex_init(&locker_mutex);
    pthread_cond_t locker_is_free;
    xpthread_cond_init();
    bool *locker = xcalloc(graph->gHash_length, sizeof(*locker));

    while (true)
    {
        graph_operation operation = dequeue_operation(params->buffer);
        if (operation.type == END_OPERATIONS)
        {
            // esco dal ciclo while
            free(locker);
            return NULL;
        }

        switch (operation.type)
        {
        case ADD_EDGE:
            int locker_index = edge_hash_index(operation.u, operation.v);
            locker_lock(&locker_mutex, &locker_is_free, locker, graph->gHash_length, locker_index);
            add_edge(graph, operation.u, operation.v, operation.weight);
            locker_unlock(&locker_mutex, &locker_is_free, locker, graph->gHash_length, locker_index);
            break;
        case REMOVE_EDGE:
            int locker_index = edge_hash_index(operation.u, operation.v);
            locker_lock(&locker_mutex, &locker_is_free, locker, graph->gHash_length, locker_index);
            remove_edge(graph, operation.u, operation.v);
            locker_unlock(&locker_mutex, &locker_is_free, locker, graph->gHash_length, locker_index);
            break;
        default:
            break;
        }

        // xpthread_mutex_unlock(&params->graph_mutex, __LINE__, __FILE__);
    }
}
