#include <stdio.h>
#include <stdlib.h>
#include "graph/msf.h"
#include "io/graph_parser.h"
#include "io/cli_parser.h"
#include "io/operation_parser.h"
#include "io/output.h"
#include "concurrency/bounded_buffer.h"
#include "concurrency/consumer.h"
#include "graph/graph.h"
#include "graph/graph_operation.h"
#include "utils/xerrori.h"
#include "utils/debug.h"

int main(int argc, char *argv[])
{

    cli_args cli_args = parse_cli_args(argc, argv);
    FILE *file = xfopen(cli_args.graph_path, "r", __LINE__, __FILE__);
    grafo *graph = parse_graph(file, cli_args.hash_size);
    fclose(file);

    mst_kruskal(graph);
    debug_print_hash_table(graph->gHash, graph->gHash_length);
    
    fprintf(stderr, "primo risultato: \n");
    print_initial_result(graph);

    FILE *operations_file = xfopen(cli_args.operations_path, "r", __LINE__, __FILE__);

    bounded_buffer buffer;
    bounded_buffer_init(&buffer, 64);

    /***************************************************
        Consumatori: in attesa di estrarre dalla coda
    ****************************************************/
    locker_init(&graph->component_locker, graph->node_count);
    graph->nmutex = cli_args.nmutex;
    graph->hash_bucket_mutexes = xcalloc(graph->nmutex, sizeof(*graph->hash_bucket_mutexes));
    for (int i = 0; i < graph->nmutex; i++)
    {
        xpthread_mutex_init(&graph->hash_bucket_mutexes[i], NULL, __LINE__, __FILE__);
    }
    xpthread_mutex_init(&graph->counters_mutex, NULL, __LINE__, __FILE__);

    consumer_params params = {.buffer = &buffer, .graph = graph};

    // consumatori che stanno in attesa di estrarre dal buffer
    pthread_t *consumers = xmalloc(cli_args.threads * sizeof(*consumers));
    for (int i = 0; i < cli_args.threads; i++)
    {
        xpthread_create(&consumers[i], NULL, consume_operations, &params, __LINE__, __FILE__);
    }
    /************************************************** */

    /*********************************************************
     * Produttore (main): inserisce le operazioni in coda
     *********************************************************/
    // produttore
    graph_operation operation;
    while (read_next_operation(operations_file, &operation))
    {
        debug_print_graph_operation(&operation);
        enqueue_operation(&buffer, operation);
    }
    fclose(operations_file);
    // la coda vuota non significa necessariamente che un consumatore abbia finito
    // occorre inserire un terminatore di operazioni che permetta di fare la join
    graph_operation end = {.type = END_OPERATIONS};
    for (int i = 0; i < cli_args.threads; i++)
    {
        enqueue_operation(&buffer, end);
    }
    /********************************************************* */

    for (int i = 0; i < cli_args.threads; i++)
    {
        // join è un punto di attesa per il thread main (produttore)
        // prosegue solo quando tutti i thread sono terminati
        // (ovvero sono ritornati NULL dalla funzione consume_operations)
        xpthread_join(consumers[i], NULL, __LINE__, __FILE__);
    }

    
    print_final_report(graph);

    bounded_buffer_destroy(&buffer);
    locker_destroy(&graph->component_locker);
    for (int i = 0; i < graph->nmutex; i++)
    {
        xpthread_mutex_destroy(&graph->hash_bucket_mutexes[i], __LINE__, __FILE__);
    }
    free(graph->hash_bucket_mutexes);
    xpthread_mutex_destroy(&graph->counters_mutex, __LINE__, __FILE__);
    free_graph(graph);
    free(consumers);

    // debug_print_hash_table(graph->gHash, graph->gHash_length);
    // fprintf(stderr, "edge count: %d numCoCo: %d costoMSF: %ld\n", graph->edge_count, graph->numCoCo, graph->costoMSF);
    // add_edge(graph, 1, 3, 3);
    // remove_edge(graph, 2, 4); // nella MSF, peso 2
    // remove_edge(graph, 5, 6); // fuori dalla MSF, peso 20
    // debug_print_hash_table(graph->gHash, graph->gHash_length);

    return EXIT_SUCCESS;
}
