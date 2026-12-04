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
            return NULL;
        }

        int u = operation.u;
        int v = operation.v;
        bool nodes_valid = check_operation_nodes(graph, u, v);
        locked_component_ids locked_components = {.u = 0, .v = 0};

        // di quanto si incrementano/decrementano i vari contatori
        operation_result result = {
            .valid = false,
            .edges_delta = 0,
            .components_delta = 0,
            .cost_delta = 0
        };
        
        if (nodes_valid)
        {
            locked_components = locker_lock(components, graph->cCon, u, v);
            if (operation.type == ADD_EDGE)
            {
                result = add_edge(graph, u, v, operation.weight);
            }
            else
            {
                result = remove_edge(graph, u, v);
            }
        }

        xpthread_mutex_lock(&graph->counters_mutex, __LINE__, __FILE__);
        if (result.valid)
        {
            graph->edge_count += result.edges_delta;
            graph->numCoCo += result.components_delta;
            graph->costoMSF += result.cost_delta;
        }
        print_operation_result(&operation, graph, result.valid);
        xpthread_mutex_unlock(&graph->counters_mutex, __LINE__, __FILE__);

        if (nodes_valid)
        {
            locker_unlock(components, graph->cCon, u, v, locked_components);
        }
    }
}
