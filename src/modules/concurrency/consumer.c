#include "concurrency/consumer.h"
#include "utils/xerrori.h"
#include <stddef.h>
#include <locker.h>
#include <hash.h>
#include "io/output.h"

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

        if (operation.u < 0 || operation.v < 0 || operation.u >= graph->node_count ||
            operation.v >= graph->node_count || operation.u >= operation.v)
        {
            print_operation_result(&operation, graph, false);
            continue;
        }

        switch (operation.type)
        {
        case ADD_EDGE:
        {
            int locker_index = edge_hash_index(operation.u, operation.v, graph->gHash_length);
            locker_lock(locker, locker_index);
            bool success = add_edge(graph, operation.u, operation.v, operation.weight);
            print_operation_result(&operation, graph, success);
            locker_unlock(locker, locker_index);
            break;
        }
        case REMOVE_EDGE:
        {
            int locker_index = edge_hash_index(operation.u, operation.v, graph->gHash_length);
            locker_lock(locker, locker_index);
            bool success = remove_edge(graph, operation.u, operation.v);
            print_operation_result(&operation, graph, success);
            locker_unlock(locker, locker_index);
            break;
        }
        default:
            break;
        }
    }
}
