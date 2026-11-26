#include "graph.h"

#include <ctype.h>
#include <string.h>
#include <time.h>

static void init_distances(int distance[], int n, int start)
{
    for (int v = 0; v < n; ++v)
        distance[v] = -1;
    distance[start] = 0;
}

/* Очередь после обхода содержит вершины в порядке обработки. */
static int bfs_matrix(const Graph *graph, int start, int distance[], int queue[])
{
    int n = graph->n;
    int tail = 0;
    init_distances(distance, n, start);
    queue[tail++] = start;

    for (int head = 0; head < tail; ++head) {
        int u = queue[head];
        for (int v = 0; v < n; ++v) {
            if (graph->matrix[u * n + v] && distance[v] == -1) {
                distance[v] = distance[u] + 1;
                queue[tail++] = v;
            }
        }
    }
    return tail;
}

static int bfs_lists(const Graph *graph, int start, int distance[], int queue[])
{
    int tail = 0;
    init_distances(distance, graph->n, start);
    queue[tail++] = start;

    for (int head = 0; head < tail; ++head) {
        int u = queue[head];
        for (const Node *node = graph->lists[u]; node; node = node->next) {
            int v = node->vertex;
            if (distance[v] == -1) {
                distance[v] = distance[u] + 1;
                queue[tail++] = v;
            }
        }
    }
    return tail;
}

static void dfs_matrix(const Graph *graph, int u, int distance[])
{
    int n = graph->n;
    int next_distance = distance[u] + 1;

    for (int v = 0; v < n; ++v) {
        if (graph->matrix[u * n + v] &&
            (distance[v] == -1 || next_distance < distance[v])) {
            distance[v] = next_distance;
            dfs_matrix(graph, v, distance);
        }
    }
}

static void dfs_lists(const Graph *graph, int u, int distance[])
{
    int next_distance = distance[u] + 1;

    for (const Node *node = graph->lists[u]; node; node = node->next) {
        int v = node->vertex;
        if (distance[v] == -1 || next_distance < distance[v]) {
            distance[v] = next_distance;
            dfs_lists(graph, v, distance);
        }
    }
}

static int read_value(const char *label, int min, int max, int default_value)
{
    char line[64];

    printf("%s (%d–%d, Enter = %d): ", label, min, max, default_value);
    if (fgets(line, sizeof line, stdin) != NULL) {
        if (strchr(line, '\n') != NULL || feof(stdin)) {
            char *first = line;
            while (isspace((unsigned char)*first))
                ++first;
            if (*first == '\0')
                return default_value;

            char *end;
            long value = strtol(first, &end, 10);
            if (end != first) {
                while (isspace((unsigned char)*end))
                    ++end;
                if (*end == '\0' && value >= min && value <= max)
                    return (int)value;
            }
        }
    }
    fputs("Недопустимый ввод.\n", stderr);
    exit(EXIT_FAILURE);
}

static void print_order(const int queue[], int count)
{
    printf("Порядок BFS:");
    for (int i = 0; i < count; ++i)
        printf(" %d", queue[i] + 1);
    putchar('\n');
}

static int run_graph(int n, int probability, int benchmark)
{
    Graph graph;
    if (!generate_graph(&graph, n, probability)) {
        free_graph(&graph);
        fputs("Недостаточно памяти.\n", stderr);
        return 0;
    }

    if (!benchmark)
        print_graph(&graph);

    int start = 0;
    while (start < n && graph.lists[start] == NULL)
        ++start;

    if (start == n) {
        puts("В графе нет рёбер. Выбрать начальную вершину с соседями невозможно.");
        free_graph(&graph);
        return 1;
    }

    if (!benchmark) {
        int default_start = start + 1;
        for (;;) {
            start = read_value("Начальная вершина", 1, n, default_start) - 1;
            if (graph.lists[start] != NULL)
                break;
            puts("У этой вершины нет соседей. Выберите другую.");
        }
    }

    const char *names[] = {"BFS матрица", "BFS списки",
                           "DFS матрица", "DFS списки"};
    int distance[4][MAX_VERTICES];
    int queue[MAX_VERTICES];
    double time_ms[4];
    int repeats = benchmark ? 10 : 1;

    for (int algorithm = 0; algorithm < 4; ++algorithm) {
        int count = 0;
        clock_t begin = clock();

        for (int run = 0; run < repeats; ++run) {
            switch (algorithm) {
            case 0:
                count = bfs_matrix(&graph, start, distance[0], queue);
                break;
            case 1:
                count = bfs_lists(&graph, start, distance[1], queue);
                break;
            case 2:
                init_distances(distance[2], n, start);
                dfs_matrix(&graph, start, distance[2]);
                break;
            case 3:
                init_distances(distance[3], n, start);
                dfs_lists(&graph, start, distance[3]);
                break;
            }
        }

        time_ms[algorithm] = 1000.0 * (clock() - begin)
                             / CLOCKS_PER_SEC / repeats;

        if (!benchmark) {
            puts(names[algorithm]);
            if (algorithm < 2)
                print_order(queue, count);
            printf("Расстояния:");
            for (int v = 0; v < n; ++v)
                printf(" %d", distance[algorithm][v]);
            putchar('\n');
        }
    }

    free_graph(&graph);
    for (int algorithm = 1; algorithm < 4; ++algorithm) {
        for (int v = 0; v < n; ++v) {
            if (distance[algorithm][v] != distance[0][v]) {
                fprintf(stderr, "Расстояния не совпали (%s, вершина %d).\n",
                        names[algorithm], v + 1);
                return 0;
            }
        }
    }

    if (benchmark) {
        printf("%4d", n);
        for (int algorithm = 0; algorithm < 4; ++algorithm)
            printf("  %12.6f", time_ms[algorithm]);
        putchar('\n');
    } else {
        puts("Все четыре вектора совпали. -1 означает недостижимую вершину.");
    }
    return 1;
}

int main(void)
{
    srand((unsigned)time(NULL));
    int mode = read_value("1 — обычный режим, 2 — замеры", 1, 2, 1);

    if (mode == 1) {
        int n = read_value("Число вершин", 1, MAX_VERTICES, 6);
        int probability = read_value("Вероятность ребра, %", 0, 100, 40);
        return run_graph(n, probability, 0)
               ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    int sizes[] = {50, 100, 200, 400, 1000};
    puts("Среднее время CPU, мс (10 запусков, вероятность ребра 10%)");
    puts("   n     BFS матрица    BFS списки   DFS матрица    DFS списки");
    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
        if (!run_graph(sizes[i], 10, 1))
            return EXIT_FAILURE;
    }
    puts("Для каждого размера все четыре вектора совпали.");
    return EXIT_SUCCESS;
}
