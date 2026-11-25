#ifndef GRAPH_H
#define GRAPH_H

#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 2000

typedef struct Node {
    int vertex;
    struct Node *next;
} Node;

typedef struct {
    int n;
    int *matrix;
    Node **lists;
} Graph;

static void free_graph(Graph *graph)
{
    if (graph->lists != NULL) {
        for (int u = 0; u < graph->n; ++u) {
            Node *node = graph->lists[u];
            while (node != NULL) {
                Node *next = node->next;
                free(node);
                node = next;
            }
        }
    }
    free(graph->lists);
    free(graph->matrix);
}

static int generate_graph(Graph *graph, int n, int probability)
{
    graph->n = n;
    graph->matrix = calloc((size_t)n * n, sizeof *graph->matrix);
    graph->lists = calloc(n, sizeof *graph->lists);
    if (graph->matrix == NULL || graph->lists == NULL)
        return 0;

    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            if (rand() % 100 < probability) {
                graph->matrix[u * n + v] = 1;
                graph->matrix[v * n + u] = 1;
            }
        }
    }

    for (int u = 0; u < n; ++u) {
        for (int v = n - 1; v >= 0; --v) {
            if (graph->matrix[u * n + v] == 0)
                continue;

            Node *node = malloc(sizeof *node);
            if (node == NULL)
                return 0;

            node->vertex = v;
            node->next = graph->lists[u];
            graph->lists[u] = node;
        }
    }
    return 1;
}

static void print_graph(const Graph *graph)
{
    int n = graph->n;

    puts("Матрица смежности");
    printf("    ");
    for (int v = 0; v < n; ++v)
        printf(" %4d", v + 1);
    putchar('\n');

    for (int u = 0; u < n; ++u) {
        printf("%4d", u + 1);
        for (int v = 0; v < n; ++v)
            printf(" %4d", graph->matrix[u * n + v]);
        putchar('\n');
    }

    puts("Списки смежности");
    for (int u = 0; u < n; ++u) {
        printf("%d:", u + 1);
        for (const Node *node = graph->lists[u]; node; node = node->next)
            printf(" %d", node->vertex + 1);
        putchar('\n');
    }
}

#endif
