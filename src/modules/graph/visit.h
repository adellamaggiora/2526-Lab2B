#ifndef VISIT_H
#define VISIT_H

#include "graph/graph.h"
#include <stddef.h>

typedef struct visit_queue
{
    int *nodes;
    int *parents; // Indici dei padri nella coda, -1 per la radice.
    int length;
    size_t capacity;
    int head;
} visit_queue;

void visit_queue_init(visit_queue *q, int start);
void visit_queue_push(visit_queue *queue, int node, int parent_index);
void visit_queue_free(visit_queue *q);
bool visit_queue_done(const visit_queue *q);

enum { BFS_NO_TARGET = -1 };

// Visita un nodo. Se accoda node_to_find, restituisce la sua posizione.
int bfs_step(const grafo *graph, visit_queue *q, int node_to_find);
// Completa la visita con BFS_NO_TARGET oppure cerca node_to_find da una coda appena inizializzata.
// Restituisce la posizione del nodo cercato nella coda o -1.
int bfs(const grafo *graph, visit_queue *q, int node_to_find);

// Richiede che q->nodes sia ordinato.
bool component_contains(const visit_queue *q, int node);

#endif
