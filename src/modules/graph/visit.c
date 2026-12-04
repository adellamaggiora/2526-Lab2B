#include "graph/visit.h"
#include "utils/compare.h"
#include "utils/xerrori.h"
#include <stdlib.h>

void visit_queue_init(visit_queue *q, int start)
{
    q->length = 0;
    q->capacity = 16;
    q->head = 0;
    q->nodes = xmalloc(q->capacity * sizeof(*q->nodes));
    q->parents = xmalloc(q->capacity * sizeof(*q->parents));
    visit_queue_push(q, start, -1);
}

void visit_queue_push(visit_queue *queue, int node, int parent_index)
{
    if ((size_t)queue->length == queue->capacity)
    {
        // La coda è piena, raddoppio i posti. Per esempio, da 16 a 32.
        queue->capacity = queue->capacity * 2;
        size_t bytes = queue->capacity * sizeof(int);
        queue->nodes = xrealloc(queue->nodes, bytes);
        queue->parents = xrealloc(queue->parents, bytes);
    }

    // length è il primo posto libero nei due array.
    queue->nodes[queue->length] = node;
    queue->parents[queue->length] = parent_index;
    queue->length++;
}

void visit_queue_free(visit_queue *q)
{
    free(q->nodes);
    free(q->parents);
}

bool visit_queue_done(const visit_queue *q)
{
    return q->head == q->length;
}

int bfs_step(const grafo *graph, visit_queue *q, int node_to_find)
{
    // Leggo il prossimo nodo e avanzo head. Il nodo resta nell'array.
    int node_index = q->head;
    int node = q->nodes[node_index];
    q->head++;

    // Nella MSF il padre è l'unico vicino già raggiunto.
    int parent_index = q->parents[node_index];
    int parent = parent_index == -1 ? -1 : q->nodes[parent_index];
    for (const elemento *neighbor = graph->vicini[node]; neighbor != NULL; neighbor = neighbor->next)
    {
        if (neighbor->msf && neighbor->id != parent)
        {
            visit_queue_push(q, neighbor->id, node_index);
            if (neighbor->id == node_to_find)
            {
                return q->length - 1;
            }
        }
    }

    return -1;
}

int bfs(const grafo *graph, visit_queue *q, int node_to_find)
{
    // Se cerco proprio il nodo di partenza, è già al posto 0.
    if (q->nodes[0] == node_to_find)
    {
        return 0;
    }

    while (!visit_queue_done(q))
    {
        int found_index = bfs_step(graph, q, node_to_find);
        if (found_index >= 0)
        {
            return found_index;
        }
    }

    return -1;
}

bool component_contains(const visit_queue *q, int node)
{
    return bsearch(&node, q->nodes, q->length, sizeof(*q->nodes), compare_int) != NULL;
}
