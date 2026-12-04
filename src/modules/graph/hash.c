#include <stddef.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include "graph/graph.h"
#include "graph/hash.h"
#include "utils/xerrori.h"




int edge_hash_index(int u, int v, int hash_table_length)
{ 
    // 31 numero primo
    size_t hash = u * 31 + v;
    return hash % hash_table_length;
}

pthread_mutex_t *get_hash_bucket_mutex(const grafo *graph, int u, int v)
{
    int bucket = edge_hash_index(u, v, graph->gHash_length);
    return &graph->hash_bucket_mutexes[bucket % graph->nmutex];
}

arco *find_edge_in_component(grafo *graph, int u, int v)
{
    pthread_mutex_t *hash_bucket_mutex = get_hash_bucket_mutex(graph, u, v);
    xpthread_mutex_lock(hash_bucket_mutex, __LINE__, __FILE__);
    arco *edge = find_edge_in_hash_table(graph->gHash, graph->gHash_length, u, v, NULL);
    xpthread_mutex_unlock(hash_bucket_mutex, __LINE__, __FILE__);
    return edge;
}

int hash_table_length(int edge_count, double load_factor)
{
    if (load_factor <= 0.0 || !isfinite(load_factor))
        return 0;

    if (edge_count == 0)
        return 1;

    double hash_table_length = ceil((double)edge_count / load_factor);
    return (int)hash_table_length;
}

arco *find_edge_in_hash_table(arco **hash_table, int hash_table_length, int u, int v, arco **previous)
{
    int edge_index = edge_hash_index(u, v, hash_table_length);
    arco *edge = hash_table[edge_index];
    arco *prev = NULL;

    while (edge != NULL && (edge->u != u || edge->v != v))
    {
        prev = edge;
        edge = edge->next;
    }

    if (previous != NULL)
        *previous = prev;

    return edge;
}

void remove_edge_from_hash_table(arco **hash_table, int hash_table_length, arco *edge, arco *previous)
{
    int edge_index = edge_hash_index(edge->u, edge->v, hash_table_length);

    // edge e' la testa della lista concatenata
    if (previous == NULL)
    {
        hash_table[edge_index] = edge->next;
    }
    else
    {
        previous->next = edge->next;
    }

    free(edge);
}

arco *insert_edge_into_hash_table(arco **hash_table, int hash_table_length, int u, int v, int w) { 
    int edge_index = edge_hash_index(u, v, hash_table_length);
    arco *new_edge = build_edge(u, v, w);
    arco *current_edge = hash_table[edge_index];

    // nessuna collisione (bucket libero)
    if (current_edge == NULL)
    {
        hash_table[edge_index] = new_edge;
    }
    else
    // se c'è collisione (bucket con almeno un arco)
    {
        while (current_edge->next != NULL)
        {
            // scorrimento della lista concatenata
            current_edge = current_edge->next;
        }
        current_edge->next = new_edge;
    }

    return new_edge;
}
