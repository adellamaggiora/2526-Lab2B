#ifndef DEBUG_H
#define DEBUG_H

#include "graph/graph.h"
#include "graph/union_find.h"
#include "graph/graph_operation.h"


void debug_print_hash_table(arco **hash_table, int table_length);

void debug_print_edge(const arco *edge);

void debug_print_pointer(const void *pointer, void (*printer_function)(const void *elem));

void debug_print_pointer_array(const void **array, size_t array_length, void (*printer_function)(const void *elem));

void debug_print_array(const void *array, size_t array_length, size_t elem_size, void (*printer_function)(const void *elem));

void debug_print_uf_node(const uf_node *node);

void debug_print_int(const void *element);

// void debug_print_bfs_node(bfs_node *node);

void debug_print_bool(const void *element);

void debug_print_graph_operation(const graph_operation *operation);

#endif

