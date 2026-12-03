#include "concurrency/consumer.h"
#include "utils/xerrori.h"
#include "io/output.h"

void *consume_operations(void *arg)
{
    consumer_params *params = arg;
    grafo *graph = params->graph;
    locker *components = &graph->component_locker;

    while (true)
    {
        graph_operation operation = dequeue_operation(params->buffer);
        if (operation.type == END_OPERATIONS)
        {
            // esco dal ciclo while
            return NULL;
        }

        // controllo della validità dei nodi dell'operazione
        if (!check_operation_nodes(graph, operation.u, operation.v))
        {
            print_operation_result(&operation, graph, false);
            continue;
        }

        int u = operation.u;
        int v = operation.v;
        locked_component_ids locked_components = locker_lock(components, graph->cCon, u, v);
        bool success;
        if (operation.type == ADD_EDGE)
        {
            success = add_edge(graph, u, v, operation.weight);
        }
        else
        {
            success = remove_edge(graph, u, v);
        }

        xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
        print_operation_result(&operation, graph, success);
        xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);

        locker_unlock(components, graph->cCon, u, v, locked_components);
    }
}
