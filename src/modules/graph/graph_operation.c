#include "graph/graph_operation.h"
#include "graph/msf.h"
#include <hash.h>
#include <components.h>
#include "utils/xerrori.h"
#include "debug.h"
#include <assert.h>
#include <stdlib.h>

bool check_operation_nodes(const grafo *graph, int u, int v)
{
    assert(graph != NULL);

    return u >= 0 && v >= 0 && u < graph->node_count && v < graph->node_count && u < v;
}

bool add_edge(grafo *graph, int u, int v, int w)
{
    // se gli identificatori dei nodi non sono validi
    if (!check_operation_nodes(graph, u, v))
    {
        return false;
    }

    pthread_mutex_t *bucket_mutex = edge_bucket_mutex(graph, u, v);
    xpthread_mutex_lock(bucket_mutex, __LINE__, __FILE__);
    // se l'arco e' gia' presente l'operazione non e' valida
    if (find_edge_in_hash_table(graph->gHash, graph->gHash_length, u, v, NULL) != NULL)
    {
        xpthread_mutex_unlock(bucket_mutex, __LINE__, __FILE__);
        return false;
    }

    // aggiunta di (u,v,w) alla tabella hash gHash
    arco *edge = insert_edge_into_hash_table(graph->gHash, graph->gHash_length, u, v, w);
    xpthread_mutex_unlock(bucket_mutex, __LINE__, __FILE__);

    // Il locker ha già prenotato le componenti di u e v, i loro ID sono stabili.
    // se u e v non appartengono alla stessa cCon allora devo aggiungere tale arco alla MSF
    if (graph->cCon[u] != graph->cCon[v])
    {
        edge->msf = true;
        xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
        graph->costoMSF += w;
        xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);
        // aggiornamento dell'array cCon delle componenti connesse
        merge_connected_components(graph, u, v);
    }
    else
    {
        // bfs fino da u a v nell'mst
        arco *max_edge = find_max_edge_on_mst_path(graph, u, v);
        // se il peso del nuovo arco (u, v, w)
        // è minore del peso max di un arco nel cammino allora lo sostituisco
        if (max_edge != NULL && w < max_edge->weight)
        {
            remove_edge_from_msf(graph, max_edge);
            edge->msf = true;
            xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
            graph->costoMSF = graph->costoMSF + (long)w - max_edge->weight;
            xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);
        }
    }

    // aggiunta di u alla lista vicini[v] e di v alla lista dei vicini[u]
    add_vicini(graph, edge);
    xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
    graph->edge_count++;
    xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);

    return true;
}

bool remove_edge(grafo *graph, int u, int v)
{
    // se gli identificatori dei nodi non sono validi
    if (!check_operation_nodes(graph, u, v))
    {
        return false;
    }

    pthread_mutex_t *bucket_mutex = edge_bucket_mutex(graph, u, v);
    xpthread_mutex_lock(bucket_mutex, __LINE__, __FILE__);
    arco *previous = NULL;
    arco *edge = find_edge_in_hash_table(graph->gHash, graph->gHash_length, u, v, &previous);
    // se l'arco non è nella tabella hash
    if (edge == NULL)
    {
        xpthread_mutex_unlock(bucket_mutex, __LINE__, __FILE__);
        return false;
    }

    arco removed = *edge;
    remove_edge_from_hash_table(graph->gHash, graph->gHash_length, edge, previous);
    xpthread_mutex_unlock(bucket_mutex, __LINE__, __FILE__);
    remove_vicini(graph, &removed);

    xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
    graph->edge_count--;
    if (removed.msf)
        graph->costoMSF -= removed.weight;
    xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);

    if (removed.msf)
    {
        // se elimino un arco che appartiene al MST allora la cCon potrebbe cambiare

        bool *Lu = bfs(graph, u, true);
        bool *Lv = bfs(graph, v, true);

        // cerco l'arco di peso minimo che collega i due sottoalberi
        arco *min_edge = NULL;
        for (int i = 0; i < graph->node_count; i++)
        {
            if (!Lu[i])
                continue;

            for (elemento *neighbour = graph->vicini[i]; neighbour != NULL; neighbour = neighbour->next)
            {
                if (Lv[neighbour->id] && (min_edge == NULL || neighbour->w < min_edge->weight))
                {
                    int x = i < neighbour->id ? i : neighbour->id;
                    int y = i < neighbour->id ? neighbour->id : i;
                    min_edge = find_edge_in_component(graph, x, y);
                }
            }
        }

        if (min_edge != NULL)
        {
            remove_vicini(graph, min_edge);
            min_edge->msf = true;
            add_vicini(graph, min_edge);
            xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
            graph->costoMSF += min_edge->weight;
            xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);
        }
        else
        {
            // i due sottoalberi diventano componenti connesse distinte
            int min_u = u;
            int min_v = v;
            for (int i = 0; i < graph->node_count; i++)
            {
                if (Lu[i] && i < min_u)
                    min_u = i;
                if (Lv[i] && i < min_v)
                    min_v = i;
            }

            locker *components = &graph->component_locker;
            xpthread_mutex_lock(&components->mutex, __LINE__, __FILE__);
            components->busy[min_u] = true;
            components->busy[min_v] = true;
            for (int i = 0; i < graph->node_count; i++)
            {
                if (Lu[i])
                    graph->cCon[i] = min_u;
                if (Lv[i])
                    graph->cCon[i] = min_v;
            }
            xpthread_mutex_unlock(&components->mutex, __LINE__, __FILE__);
            xpthread_mutex_lock(&graph->stats_mutex, __LINE__, __FILE__);
            graph->numCoCo++;
            xpthread_mutex_unlock(&graph->stats_mutex, __LINE__, __FILE__);
        }

        free(Lu);
        free(Lv);
    }

    return true;
}
