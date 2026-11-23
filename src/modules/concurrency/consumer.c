#include "concurrency/consumer.h"
#include "utils/xerrori.h"
#include <stddef.h>

void *consume_operations(void *arg)
{
    consumer_params *params = arg;
    grafo *graph = params->graph;

    while (true)
    {
        graph_operation operation = dequeue_operation(params->buffer);
        if (operation.type == END_OPERATIONS)
            return NULL;

        // Il mutex del buffer è già stato rilasciato da dequeue_operation.
        // Un mutex distinto protegge tutte le strutture e i contatori del grafo.
        xpthread_mutex_lock(&params->graph_mutex, __LINE__, __FILE__);
        switch (operation.type)
        {
        case ADD_EDGE:
            add_edge(graph, operation.u, operation.v, operation.weight);
            break;
        case REMOVE_EDGE:
            remove_edge(graph, operation.u, operation.v);
            break;
        default:
            break;
        }
        xpthread_mutex_unlock(&params->graph_mutex, __LINE__, __FILE__);
    }
}
