#include "io/output.h"
#include "utils/xerrori.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void print_initial_result(const grafo *graph)
{
    assert(graph != NULL);

    printf("%d %d %ld\n", graph->edge_count, graph->numCoCo, graph->costoMSF);
}

void print_operation_result(const graph_operation *operation, const grafo *graph, bool success)
{
    assert(operation != NULL);
    assert(graph != NULL);

    switch (operation->type)
    {
    case ADD_EDGE:
        if (success)
            printf("+ %d %d %d %d %d %ld\n", operation->u, operation->v, operation->weight,
                   graph->edge_count, graph->numCoCo, graph->costoMSF);
        else
            printf("+ %d %d %d 0\n", operation->u, operation->v, operation->weight);
        break;
    case REMOVE_EDGE:
        if (success)
            printf("- %d %d %d %d %ld\n", operation->u, operation->v,
                   graph->edge_count, graph->numCoCo, graph->costoMSF);
        else
            printf("- %d %d 0\n", operation->u, operation->v);
        break;
    default:
        break;
    }
}

void print_final_report(const grafo *graph)
{
    assert(graph != NULL);

    printf("Operazioni terminate\n");

    int edge_count = 0;
    int nonempty_buckets = 0;
    int max_length = 0;
    long msf_cost = 0;

    for (int i = 0; i < graph->gHash_length; i++)
    {
        int length = 0;
        for (const arco *edge = graph->gHash[i]; edge != NULL; edge = edge->next)
        {
            length++;
            edge_count++;
            if (edge->msf)
                msf_cost += edge->weight;
        }

        if (length > 0)
            nonempty_buckets++;
        if (length > max_length)
            max_length = length;
    }

    int component_count = 0;
    bool *seen_components = xcalloc(graph->node_count, sizeof(*seen_components));
    for (int i = 0; i < graph->node_count; i++)
    {
        int component = graph->cCon[i];
        assert(component >= 0 && component < graph->node_count);
        if (!seen_components[component])
        {
            seen_components[component] = true;
            component_count++;
        }
    }
    free(seen_components);

    double average_length = nonempty_buckets > 0 ? (double)edge_count / nonempty_buckets : 0.0;
    printf("Numero posizioni non vuote: %d\n", nonempty_buckets);
    printf("Lunghezza media liste: %.7f\n", average_length);
    printf("Lunghezza massima liste: %d\n", max_length);
    printf("%d %d %ld\n", edge_count, component_count, msf_cost);
}
