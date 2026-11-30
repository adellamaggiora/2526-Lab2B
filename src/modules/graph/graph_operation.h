#ifndef GRAPH_OPERATIONS_H
#define GRAPH_OPERATIONS_H

#include "graph/graph.h"


typedef enum graph_operation_type {
    ADD_EDGE,
    REMOVE_EDGE,
    END_OPERATIONS
} graph_operation_type;


// operazione parsata e inserita nel buffer
typedef struct graph_operation {
    graph_operation_type type;
    int u;
    int v;
    int weight;
} graph_operation;


// Verifica i limiti dei nodi e l'invariante u < v, senza accedere alla hash.
bool check_operation_nodes(const grafo *graph, int u, int v);

bool add_edge(grafo *graph, int u, int v, int w);

bool remove_edge(grafo *graph, int u, int v);




#endif
