#ifndef OUTPUT_H
#define OUTPUT_H

// Modulo per la gestione della stampa dei risultati su stdout.
#include "graph/graph.h"
#include "graph/graph_operation.h"

void print_initial_result(const grafo *graph);

void print_operation_result(const graph_operation *operation, const grafo *graph, bool success);

void print_final_report(const grafo *graph);

#endif
