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
    locker *locker = params->locker;

    while (true)
    {
        graph_operation operation = dequeue_operation(params->buffer);
        if (operation.type == END_OPERATIONS)
        {
            // esco dal ciclo while
            return NULL;
        }

        switch (operation.type)
        {
        case ADD_EDGE:
        {
            int locker_index = edge_hash_index(operation.u, operation.v, graph->gHash_length);
            locker_lock(locker, locker_index);
            add_edge(graph, operation.u, operation.v, operation.weight);
            locker_unlock(locker, locker_index);
            break;
        }
        case REMOVE_EDGE:
        {
            int locker_index = edge_hash_index(operation.u, operation.v, graph->gHash_length);
            locker_lock(locker, locker_index);
            remove_edge(graph, operation.u, operation.v);
            locker_unlock(locker, locker_index);
            break;
        }
        default:
            break;
        }
    }
}
