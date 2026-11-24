/* gcc -std=c11 -Wall -Wextra -Wpedantic -Werror check.c -o /tmp/lab9-check && /tmp/lab9-check */
#define main lab_main
#include "main.c"
#undef main
#include <assert.h>

int main(void) {
    Graph g = graph_new(5);
    edge(&g, 0, 1, 1, 0);
    edge(&g, 1, 2, 1, 0);
    edge(&g, 2, 3, 1, 0);
    edge(&g, 0, 3, 1, 0);
    graph_lists(&g);
    const int expected[] = {0, 1, 2, 1, -1};
    int d[5];
    for (int mode = 0; mode < 4; ++mode) {
        distances(&g, 0, mode, d);
        for (int v = 0; v < 5; ++v) assert(d[v] == expected[v]);
        distances(&g, 4, mode, d);
        for (int v = 0; v < 5; ++v) assert(d[v] == (v == 4 ? 0 : -1));
    }
    graph_free(&g);
    puts("OK");
    return 0;
}
