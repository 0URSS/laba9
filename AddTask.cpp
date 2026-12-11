#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <locale.h>
#include <queue>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

#define MAX_N 2000
#define TIME_REPEATS 1000

static volatile int result_sink = 0;

struct Node {
    int vertex;
    Node* next;
};

/* создаёт матрицу смежности порядка n, заполненную нулями */
int** createMatrix(int n) {
    int** a = (int**)malloc(n * sizeof(int*));
    if (!a) { printf("Ошибка выделения памяти\n"); exit(1); }
    for (int i = 0; i < n; i++) {
        a[i] = (int*)calloc(n, sizeof(int));
        if (!a[i]) { printf("Ошибка выделения памяти\n"); exit(1); }
    }
    return a;
}

/* освобождает память, занятую матрицей смежности */
void freeMatrix(int** a, int n) {
    if (!a) return;
    for (int i = 0; i < n; i++) free(a[i]);
    free(a);
}

/* заполняет матрицу случайного неориентированного графа, ребро появляется с вероятностью p процентов */
void generateMatrix(int** a, int n, int p) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            a[i][j] = 0;

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if ((rand() % 100) < p) {
                a[i][j] = 1;
                a[j][i] = 1;
            }
        }
    }
}

/* выводит матрицу смежности на экран */
void printMatrix(int** a, int n) {
    printf("\nМатрица смежности графа G:\n");
    printf("    ");
    for (int j = 0; j < n; j++) printf("%3d", j + 1);
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("%3d|", i + 1);
        for (int j = 0; j < n; j++)
            printf("%3d", a[i][j]);
        printf("\n");
    }
}

/* строит списки смежности по матрице, соседи идут по возрастанию номеров */
Node** createLists(int** a, int n) {
    Node** list = (Node**)malloc(n * sizeof(Node*));
    if (!list) { printf("Ошибка выделения памяти\n"); exit(1); }

    for (int i = 0; i < n; i++) {
        list[i] = NULL;
        for (int j = n - 1; j >= 0; j--) {
            if (a[i][j] == 1) {
                Node* temp = (Node*)malloc(sizeof(Node));
                if (!temp) { printf("Ошибка выделения памяти\n"); exit(1); }
                temp->vertex = j;
                temp->next = list[i];
                list[i] = temp;
            }
        }
    }
    return list;
}

/* выводит списки смежности на экран */
void printLists(Node** list, int n) {
    printf("\nСписки смежности:\n");
    for (int i = 0; i < n; i++) {
        printf("%3d -> ", i + 1);
        Node* temp = list[i];
        while (temp != NULL) {
            printf("%d ", temp->vertex + 1);
            temp = temp->next;
        }
        printf("\n");
    }
}

/* освобождает память, занятую списками смежности */
void deleteLists(Node** list, int n) {
    if (!list) return;
    for (int i = 0; i < n; i++) {
        Node* temp = list[i];
        while (temp != NULL) {
            Node* next = temp->next;
            free(temp);
            temp = next;
        }
    }
    free(list);
}

/* сбрасывает расстояния: все вершины недостижимы, кроме стартовой */
void reset_dist(int* DIST, int n, int start_v) {
    for (int i = 0; i < n; i++) DIST[i] = -1;
    DIST[start_v] = 0;
}

/* выводит расстояния от стартовой вершины */
void print_dist(int* DIST, int n, int start, const char* title) {
    printf("%s от вершины %d:\n", title, start + 1);
    for (int i = 0; i < n; i++) {
        printf("  до вершины %3d: ", i + 1);
        if (DIST[i] == -1) printf("недостижима\n");
        else               printf("%d\n", DIST[i]);
    }
}

/* выводит порядок обхода вершин */
void print_order(int* order, int len) {
    printf("Порядок обхода: ");
    for (int i = 0; i < len; i++) {
        if (i) printf(" -> ");
        printf("%d", order[i] + 1);
    }
    printf("\n");
}

/* обход в ширину по матрице смежности, порядок обхода пишется в order */
int along_the_width(int start, int n, int** a, int* DIST, int* order, int* ord_len) {
    queue<int> q;
    int count = 0;

    q.push(start);
    *ord_len = 0;
    order[(*ord_len)++] = start;

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        count++;

        for (int i = 0; i < n; i++) {
            if (a[v][i] == 1 && DIST[i] == -1) {
                DIST[i] = DIST[v] + 1;
                q.push(i);
                order[(*ord_len)++] = i;
            }
        }
    }
    return count;
}

/* обход в ширину по спискам смежности, порядок обхода пишется в order */
int along_the_width_list(int start, Node** list, int* DIST, int* order, int* ord_len) {
    queue<int> q;
    int count = 0;

    q.push(start);
    *ord_len = 0;
    order[(*ord_len)++] = start;

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        count++;

        Node* temp = list[v];
        while (temp != NULL) {
            int u = temp->vertex;
            if (DIST[u] == -1) {
                DIST[u] = DIST[v] + 1;
                q.push(u);
                order[(*ord_len)++] = u;
            }
            temp = temp->next;
        }
    }
    return count;
}

/* обход в глубину по матрице: вершина пишется в order при первом заходе в неё */
int Go_deep_matrix(int v, int n, int** a, int* DIST, int* order, int* ord_len) {
    int count = 1;

    for (int i = 0; i < n; i++) {
        if (a[v][i] == 1 && DIST[i] == -1) {
            DIST[i] = DIST[v] + 1;
            order[(*ord_len)++] = i;
            count += Go_deep_matrix(i, n, a, DIST, order, ord_len);
        }
    }
    return count;
}

/* обход в глубину по спискам: вершина пишется в order при первом заходе в неё */
int Go_deep_list(int v, Node** list, int* DIST, int* order, int* ord_len) {
    int count = 1;

    Node* temp = list[v];
    while (temp != NULL) {
        int u = temp->vertex;
        if (DIST[u] == -1) {
            DIST[u] = DIST[v] + 1;
            order[(*ord_len)++] = u;
            count += Go_deep_list(u, list, DIST, order, ord_len);
        }
        temp = temp->next;
    }
    return count;
}

/* среднее время BFS и DFS по матрице и спискам, секунды */
struct Times {
    double bfs_matrix;
    double bfs_list;
    double dfs_matrix;
    double dfs_list;
};

/* замеряет суммарное время четырёх обходов за TIME_REPEATS прогонов */
Times measure_all(int n, int start, int** a, Node** list,
                  int* DIST, int* order, int* ord_len) {
    Times t;
    double sum;
    chrono::steady_clock::time_point t1, t2;

    sum = 0;
    for (int r = 0; r < TIME_REPEATS; r++) {
        reset_dist(DIST, n, start);
        t1 = chrono::steady_clock::now();
        result_sink += along_the_width(start, n, a, DIST, order, ord_len);
        t2 = chrono::steady_clock::now();
        sum += chrono::duration<double>(t2 - t1).count();
    }
    t.bfs_matrix = sum;

    sum = 0;
    for (int r = 0; r < TIME_REPEATS; r++) {
        reset_dist(DIST, n, start);
        t1 = chrono::steady_clock::now();
        result_sink += along_the_width_list(start, list, DIST, order, ord_len);
        t2 = chrono::steady_clock::now();
        sum += chrono::duration<double>(t2 - t1).count();
    }
    t.bfs_list = sum;

    sum = 0;
    for (int r = 0; r < TIME_REPEATS; r++) {
        reset_dist(DIST, n, start);
        *ord_len = 0;
        order[(*ord_len)++] = start;
        t1 = chrono::steady_clock::now();
        result_sink += Go_deep_matrix(start, n, a, DIST, order, ord_len);
        t2 = chrono::steady_clock::now();
        sum += chrono::duration<double>(t2 - t1).count();
    }
    t.dfs_matrix = sum;

    sum = 0;
    for (int r = 0; r < TIME_REPEATS; r++) {
        reset_dist(DIST, n, start);
        *ord_len = 0;
        order[(*ord_len)++] = start;
        t1 = chrono::steady_clock::now();
        result_sink += Go_deep_list(start, list, DIST, order, ord_len);
        t2 = chrono::steady_clock::now();
        sum += chrono::duration<double>(t2 - t1).count();
    }
    t.dfs_list = sum;

    return t;
}

/* выводит строку сравнения времени для графа заданного порядка */
void printTimeRow(int n, int p, bool withDensity) {
    int** testMatrix = createMatrix(n);
    generateMatrix(testMatrix, n, p);
    Node** testList = createLists(testMatrix, n);

    int* DIST = (int*)malloc(n * sizeof(int));
    int* order = (int*)malloc(n * sizeof(int));
    if (!DIST || !order) { printf("Ошибка выделения памяти\n"); exit(1); }

    int ord_len = 0;
    Times t = measure_all(n, 0, testMatrix, testList, DIST, order, &ord_len);

    char label[32];
    if (withDensity) {
        snprintf(label, sizeof(label), "%d (%d%%)", n, p);
    }
    else {
        snprintf(label, sizeof(label), "%d", n);
    }

    printf("%-15s %-18.6f %-18.6f %-18.6f %-18.6f\n",
           label, t.bfs_matrix, t.bfs_list, t.dfs_matrix, t.dfs_list);

    free(DIST);
    free(order);
    deleteLists(testList, n);
    freeMatrix(testMatrix, n);
}

/* точка входа: ввод графа, четыре обхода, сравнение времени */
int main() {
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif
    setlocale(LC_ALL, "Russian");
    srand((unsigned)time(NULL));

    int n, p, start;

    printf("\nВведите количество вершин (1..%d): ", MAX_N);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_N) {
        printf("Некорректное количество вершин!\n");
        return 1;
    }

    printf("Введите вероятность появления ребра (0..100): ");
    if (scanf("%d", &p) != 1 || p < 0 || p > 100) {
        printf("Некорректная вероятность!\n");
        return 1;
    }

    int** a = createMatrix(n);
    generateMatrix(a, n, p);

    printMatrix(a, n);

    Node** list = createLists(a, n);

    printLists(list, n);

    printf("\nВведите начальную вершину (1..%d): ", n);
    if (scanf("%d", &start) != 1 || start < 1 || start > n) {
        printf("Некорректная начальная вершина!\n");
        freeMatrix(a, n);
        deleteLists(list, n);
        return 1;
    }
    start--;

    int* DIST = (int*)malloc(n * sizeof(int));
    int* order = (int*)malloc(n * sizeof(int));
    if (!DIST || !order) {
        printf("Ошибка выделения памяти\n");
        freeMatrix(a, n);
        deleteLists(list, n);
        exit(1);
    }

    int ord_len = 0;

    printf("\nBFS по матрице (std::queue)\n");
    reset_dist(DIST, n, start);
    along_the_width(start, n, a, DIST, order, &ord_len);
    print_order(order, ord_len);
    print_dist(DIST, n, start, "Кратчайшие расстояния");

    printf("\nBFS по спискам смежности (std::queue)\n");
    reset_dist(DIST, n, start);
    along_the_width_list(start, list, DIST, order, &ord_len);
    print_order(order, ord_len);
    print_dist(DIST, n, start, "Кратчайшие расстояния");

    printf("\nDFS по матрице\n");
    reset_dist(DIST, n, start);
    ord_len = 0;
    order[ord_len++] = start;
    Go_deep_matrix(start, n, a, DIST, order, &ord_len);
    print_order(order, ord_len);
    print_dist(DIST, n, start, "Расстояния по дереву обхода");

    printf("\nDFS по спискам смежности\n");
    reset_dist(DIST, n, start);
    ord_len = 0;
    order[ord_len++] = start;
    Go_deep_list(start, list, DIST, order, &ord_len);
    print_order(order, ord_len);
    print_dist(DIST, n, start, "Расстояния по дереву обхода");

    free(DIST);
    free(order);
    deleteLists(list, n);
    freeMatrix(a, n);

    printf("сравнение времени BFS и DFS\n");
    printf("%-15s %-18s %-18s %-18s %-18s\n",
           "Вершины",
           "BFS матрица",
           "BFS списки",
           "DFS матрица",
           "DFS списки");

    int sizes[] = { 5, 10, 50, 100, 200 };
    int sizeCount = sizeof(sizes) / sizeof(sizes[0]);
    for (int k = 0; k < sizeCount; k++) {
        printTimeRow(sizes[k], p, false);
    }
    printTimeRow(100, 30, true);
    printTimeRow(100, 80, true);

    return 0;
}
