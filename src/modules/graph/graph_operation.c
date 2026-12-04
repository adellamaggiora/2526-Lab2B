#include "graph/graph_operation.h"
#include "graph/components.h"
#include "graph/hash.h"
#include "graph/msf.h"
#include "graph/visit.h"
#include "utils/compare.h"
#include "utils/xerrori.h"
#include <assert.h>
#include <stdlib.h>

bool check_operation_nodes(const grafo *graph, int u, int v)
{
    assert(graph != NULL);

    // u < v è un invariante delle specifiche
    // dato che il grafo non è orientato e non ha self-loop avremo sempre `u<v`. 
    return u >= 0 && v >= 0 && u < graph->node_count && v < graph->node_count && u < v;
}

static void set_vicini_msf(grafo *graph, int a, int b, bool value)
{
    elemento *from_a = graph->vicini[a];
    while (from_a != NULL && from_a->id < b)
    {
        from_a = from_a->next;
    }
    assert(from_a != NULL && from_a->id == b);
    from_a->msf = value;

    elemento *from_b = graph->vicini[b];
    while (from_b != NULL && from_b->id < a)
    {
        from_b = from_b->next;
    }
    assert(from_b != NULL && from_b->id == a);
    from_b->msf = value;
}

operation_result add_edge(grafo *graph, int u, int v, int w)
{
    operation_result result = {
        .valid = false,
        .edges_delta = 0,
        .components_delta = 0,
        .cost_delta = 0
    };

    if (!check_operation_nodes(graph, u, v))
    {
        return result;
    }

    // Prendo il mutex prima di cercare. Anche un thread su un'altra
    // componente può modificare lo stesso bucket, potrebbe cancellare
    // un altro arco sempre dentro lo stesso bucket
    pthread_mutex_t *hash_bucket_mutex = get_hash_bucket_mutex(graph, u, v);
    xpthread_mutex_lock(hash_bucket_mutex, __LINE__, __FILE__);

    // se un arco è già esistente nel grafo allora non posso aggiungerlo
    if (find_edge_in_hash_table(graph->gHash, graph->gHash_length, u, v, NULL) != NULL)
    {
        xpthread_mutex_unlock(hash_bucket_mutex, __LINE__, __FILE__);
        return result;
    }

    // altrimenti lo inserisco
    arco *edge = insert_edge_into_hash_table(graph->gHash, graph->gHash_length, u, v, w);
    xpthread_mutex_unlock(hash_bucket_mutex, __LINE__, __FILE__);

    result.valid = true;
    // gli archi si sono incrementati di 1
    result.edges_delta = 1;


    // se le due componenti connesse di u e v sono diverse
    if (graph->cCon[u] != graph->cCon[v])
    {
        edge->msf = true;
        result.cost_delta = w;
        result.components_delta = -1;
        merge_connected_components(graph, u, v);
    }
    else
    {
        // sostituzione dell'arco massimo nel MST
        arco *max_edge = find_max_edge_on_mst_path(graph, u, v);
        if (max_edge != NULL && w < max_edge->weight)
        {
            result.cost_delta = (long)w - max_edge->weight;
            max_edge->msf = false;
            set_vicini_msf(graph, max_edge->u, max_edge->v, false);
            edge->msf = true;
        }
    }

    add_vicini(graph, edge);
    return result;
}

// Parto dal lato più piccolo e cerco l'arco meno costoso che ricollega i due pezzi.
static arco *find_replacement_edge(grafo *graph, const visit_queue *small)
{
    int min_x = -1;
    int min_y = -1;
    int min_weight = 0;
    for (int i = 0; i < small->length; i++)
    {
        int node = small->nodes[i];
        for (const elemento *neighbor = graph->vicini[node]; neighbor != NULL; neighbor = neighbor->next)
        {
            if ((min_x == -1 || neighbor->w < min_weight) &&
                !component_contains(small, neighbor->id))
            {
                min_x = node;
                min_y = neighbor->id;
                min_weight = neighbor->w;
            }
        }
    }

    if (min_x == -1)
    {
        return NULL;
    }

    int a = min_x < min_y ? min_x : min_y;
    int b = min_x < min_y ? min_y : min_x;
    arco *replacement = find_edge_in_component(graph, a, b);
    assert(replacement != NULL);
    return replacement;
}

// Il pezzo col minimo originale tiene il suo ID. All'altro ne assegno uno nuovo.
static void split_component(grafo *graph, int old_id, visit_queue *small, visit_queue *large)
{
    visit_queue *nodes_to_update = small;
    int new_id = small->nodes[0];

    if (new_id == old_id)
    {
        bfs(graph, large, BFS_NO_TARGET);
        nodes_to_update = large;
        new_id = large->nodes[0];
        for (int i = 1; i < large->length; i++)
        {
            if (large->nodes[i] < new_id)
            {
                new_id = large->nodes[i];
            }
        }
    }

    locker *components = &graph->component_locker;
    xpthread_mutex_lock(&components->mutex, __LINE__, __FILE__);
    components->busy[new_id] = true;
    for (int i = 0; i < nodes_to_update->length; i++)
    {
        graph->cCon[nodes_to_update->nodes[i]] = new_id;
    }
    xpthread_mutex_unlock(&components->mutex, __LINE__, __FILE__);
}


// cancellazione di un arco
operation_result remove_edge(grafo *graph, int u, int v)
{
    operation_result result = {
        .valid = false,
        .edges_delta = 0,
        .components_delta = 0,
        .cost_delta = 0
    };

    if (!check_operation_nodes(graph, u, v))
    {
        return result;
    }

    pthread_mutex_t *hash_bucket_mutex = get_hash_bucket_mutex(graph, u, v);
    xpthread_mutex_lock(hash_bucket_mutex, __LINE__, __FILE__);
    arco *previous = NULL;
    arco *edge = find_edge_in_hash_table(graph->gHash, graph->gHash_length, u, v, &previous);
    bool exists = edge != NULL;
    arco removed;
    if (exists)
    {
        // Copio l'arco prima che la rimozione dalla hash lo liberi.
        removed = *edge;
        remove_edge_from_hash_table(graph->gHash, graph->gHash_length, edge, previous);
    }
    xpthread_mutex_unlock(hash_bucket_mutex, __LINE__, __FILE__);

    if (!exists)
    {
        return result;
    }

    remove_vicini(graph, &removed);
    result.valid = true;
    result.edges_delta = -1;
    if (!removed.msf)
    {
        return result;
    }

    result.cost_delta = -(long)removed.weight;
    visit_queue u_queue;
    visit_queue v_queue;
    visit_queue_init(&u_queue, u);
    visit_queue_init(&v_queue, v);
    // Faccio un passo per lato. La prima coda che finisce contiene tutti i nodi del lato più piccolo.
    while (!visit_queue_done(&u_queue) && !visit_queue_done(&v_queue))
    {
        bfs_step(graph, &u_queue, BFS_NO_TARGET);
        bfs_step(graph, &v_queue, BFS_NO_TARGET);
    }

    visit_queue *small = visit_queue_done(&u_queue) ? &u_queue : &v_queue;
    visit_queue *large = small == &u_queue ? &v_queue : &u_queue;
    qsort(small->nodes, small->length, sizeof(*small->nodes), compare_int);

    arco *replacement = find_replacement_edge(graph, small);
    if (replacement != NULL)
    {
        replacement->msf = true;
        set_vicini_msf(graph, replacement->u, replacement->v, true);
        result.cost_delta += replacement->weight;
    }
    else
    {
        split_component(graph, graph->cCon[u], small, large);
        result.components_delta = 1;
    }

    visit_queue_free(&u_queue);
    visit_queue_free(&v_queue);
    return result;
}
