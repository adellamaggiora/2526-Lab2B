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
            // esco dal ciclo while
            return NULL;

        // il grafo è aggiornato in maniera concorrente perchè condiviso da tutti i thread

        // il mutex non va bene perchè protegge il grafo (gHash)
        // ma blocca anche le operazioni indipendenti
        // xpthread_mutex_lock(&params->graph_mutex, __LINE__, __FILE__);


        // serve un mutex per ogni indice della ghash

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



        // xpthread_mutex_unlock(&params->graph_mutex, __LINE__, __FILE__);
    }
}
