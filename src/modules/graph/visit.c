#include "graph/visit.h"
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

void visit_queue_push(visit_queue *q, int node, int parent_index)
{
    if ((size_t)q->length == q->capacity)
    {
        q->capacity *= 2;
        q->nodes = xrealloc(q->nodes, q->capacity * sizeof(*q->nodes));
        q->parents = xrealloc(q->parents, q->capacity * sizeof(*q->parents));
    }

    q->nodes[q->length] = node;
    q->parents[q->length] = parent_index;
    q->length++;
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

int bfs_step(const grafo *graph, visit_queue *q, int target)
{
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
            if (neighbor->id == target)
            {
                return q->length - 1;
            }
        }
    }

    return -1;
}

int bfs(const grafo *graph, visit_queue *q, int target)
{
    if (q->nodes[0] == target)
    {
        return 0;
    }

    while (!visit_queue_done(q))
    {
        int target_index = bfs_step(graph, q, target);
        if (target_index >= 0)
        {
            return target_index;
        }
    }

    return -1;
}

int compare_int(const void *a, const void *b)
{
    int first = *(const int *)a;
    int second = *(const int *)b;
    return (first > second) - (first < second);
}

bool component_contains(const visit_queue *q, int node)
{
    return bsearch(&node, q->nodes, q->length, sizeof(*q->nodes), compare_int) != NULL;
}
