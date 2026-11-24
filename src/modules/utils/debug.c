#include <stdio.h>
#include "utils/debug.h"
#include "graph/graph_operation.h"

void debug_print_hash_table(arco **hash_table, int table_length)
{
    for (int i = 0; i < table_length; i++)
    {
        arco *edge = hash_table[i];
        fprintf(stderr, "gHash[%d]:\n", i);
        while (edge != NULL)
        {
            debug_print_edge(edge);
            edge = edge->next;
        }
    }
}

void debug_print_int(const void *element)
{
    fprintf(stderr, "%d \n", *(const int *)element);
}

void debug_print_bool(const void *element)
{
    fprintf(stderr, "%d \n", *(const bool *)element);
}

// const perchè sola lettura
void debug_print_edge(const arco *edge)
{
    fprintf(stderr, "->(u %d, v %d, w %d, msf %s)\n",
            edge->u, edge->v, edge->weight,
            edge->msf ? "true" : "false");
}

void debug_print_uf_node(const uf_node *node)
{
    fprintf(stderr, "->(id %d, rank %d, parent_id %d)\n",
            node->id,
            node->rank,
            node->parent ? node->parent->id : -1);
}

// void debug_print_bfs_node(bfs_node *node)
// {
//     fprintf(stderr, "->(visited %d, parent %d, weigth %d)\n",
//             node->visited? 1 : 0,
//             node->parent,
//             node->weight);
// }

// prende una funzione come parametro
void debug_print_pointer(const void *pointer, void (*printer_function)(const void *elem))
{
    if (printer_function != NULL)
    {
        printer_function(pointer);
    }
}

void debug_print_pointer_array(
    const void **array,
    size_t array_length,
    void (*printer_function)(const void *elem))
{
    for (size_t i = 0; i < array_length; i++)
    {
        const void *pointer = array[i];
        debug_print_pointer(pointer, printer_function);
    }
}

void debug_print_array(
    const void *array,
    size_t array_length,
    size_t elem_size,
    void (*printer_function)(const void *elem))
{
    // char = 1 byte -> posso spostare facilmente il puntatore di elem_size byte
    const char *ptr = array;

    for (size_t i = 0; i < array_length; i++)
    {
        printer_function(ptr);
        ptr += elem_size;
    }
}

void debug_print_graph_operation(const graph_operation *operation)
{

    char *operation_type;
    switch (operation->type)
    {
    case ADD_EDGE:
        operation_type = "add edge";
        break;
    case REMOVE_EDGE:
        operation_type = "remove edge";
        break;
    case END_OPERATIONS:
        operation_type = "end operation";
        break;
    default:
        break;
    }

    fprintf(stderr, "%s \n", operation_type);
}
