#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <math.h>

#define MAXN 500
#define MAXM (MAXN * (MAXN - 1) / 2)

const uint64_t MASK_EDGE = 0xAAAAAAAAAAAAAAAAULL;
const uint64_t MASK_NOEDGE = 0x5555555555555555ULL;

typedef struct {
    int n;
    int m;
    int adj[MAXN][MAXN];
}Graph;

static uint64_t rand64(void) {
    uint64_t a = ((uint64_t)rand() << 32) ^ rand();
    uint64_t b = ((uint64_t)rand() << 16) ^ rand();

    return a ^ (b << 1);
}

static void shuffle_int(int *a, int n) {
    for (int i = n - 1; i > 0; --i) {
        int j = rand() % (i+1);
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

static int generate_graph_with_cycle(int n, int m, const char *out_graph_file, const char *out_cycle_file) {
    if (n < 3 || n > MAXN) {
        fprintf(stderr, "Invalid n\n");
        return -1;
    }

    int maxEdges = n * (n - 1) / 2;

    if (m < n || m > maxEdges) {
        fprintf(stderr, "Invalid m: must satisfy n <= m <= %d\n", maxEdges);
        return -1;
    }

    int adj[MAXN][MAXN];

    for(int i = 0;i<n;++i)
        for(int j = 0;j<n;++j)
            adj[i][j] = 0;

    int *perm = malloc(sizeof(int)*n);

    if(!perm){
        perror("malloc");
        return -1;
    }

    for(int i = 0;i<n;++i)
        perm[i] = i + 1;

    shuffle_int(perm, n);

    int edges_added = 0;

    for(int i = 0;i < n;++i){
        int a = perm[i] - 1;
        int b = perm[(i + 1) % n] - 1;

        if(!adj[a][b]){
            adj[a][b] = adj[b][a] = 1;
            edges_added++;
        }
    }

    while(edges_added < m){
        int u = rand() % n;
        int v = rand() % n;

        if(u == v)
            continue;

        if(adj[u][v])
            continue;

        adj[u][v] = adj[v][u] = 1;
        edges_added++;
    }

    FILE *fg = fopen(out_graph_file, "w");
    FILE *fc = fopen(out_cycle_file, "w");

    if(fg == NULL || fc == NULL){
        perror("fopen");
        free(perm);
        return -1;
    }

    for(int i = 0;i < n;++i)
        for(int j = i + 1;j < n;++j)
            if(adj[i][j])
                fprintf(fg, "%d %d\n", i+1, j+1);

    fclose(fg);

    for(int i = 0;i < n;++i){
        if(i)
            fprintf(fc, " ");

        fprintf(fc, "%d", perm[i]);
    }

    fprintf(fc, "\n");
    fclose(fc);
    free(perm);
    printf("graph %s | cycle %s (n=%d m=%d)\n", out_graph_file, out_cycle_file, n, m);

    return 0;
}

static int read_graph_strict(const char *fname, Graph *G)
{
    FILE *f = fopen(fname, "r");

    if(!f){
        perror("fopen");
        return -1;
    }

    int u, v;
    int max_vertex = 0;
    int edges_read = 0;
    int U[MAXM], V[MAXM];

    while(fscanf(f, "%d %d", &u, &v) == 2){
        if(u <= 0 || v <= 0){
            fprintf(stderr, "must be positive integers\n");
            fclose(f);
            return -1;
        }

        if(u == v){
            fprintf(stderr, "Self-loop\n");
            fclose(f);
            return -1;
        }

        U[edges_read] = u;
        V[edges_read] = v;
        edges_read++;

        if(edges_read >= MAXM){
            fprintf(stderr, "Too many edges\n");
            fclose(f);
            return -1;
        }

        if(u > max_vertex)
            max_vertex = u;

        if(v > max_vertex)
            max_vertex = v;
    }

    fclose(f);

    G->n = max_vertex;
    G->m = edges_read;

    if(G->n > MAXN){
        fprintf(stderr, "Graph is too large\n");
        return -1;
    }

    for(int i = 0; i < G->n; ++i)
        for(int j = 0; j < G->n; ++j)
            G->adj[i][j] = 0;

    for(int i = 0; i < edges_read; i++){
        u = U[i];
        v = V[i];

        if(G->adj[u - 1][v - 1]){
            fprintf(stderr, "Duplicate edge\n");
            return -1;
        }

        G->adj[u - 1][v - 1] = G->adj[v - 1][u - 1] = 1;
    }

    return 0;
}

static int read_cycle_strict(const char *fname, int *cycle, int n_expected)
{
    FILE *f = fopen(fname, "r");

    if(!f){
        perror("fopen");
        return -1;
    }

    int count = 0;

    while(count < n_expected && fscanf(f, "%d", &cycle[count]) == 1){
        if(cycle[count] < 1 || cycle[count] > n_expected){
            fprintf(stderr, "Cycle out of range\n");
            fclose(f);
            return -1;
        }

        count++;
    }

    if(count != n_expected){
        fprintf(stderr, "Cycle file must contain\n");
        fclose(f);
        return -1;
    }

    int tmp;

    if(fscanf(f, "%d", &tmp) == 1){
        fprintf(stderr, "Cycle file contains more numbers\n");
        fclose(f);
        return -1;
    }

    fclose(f);

    return 0;
}

static int validate_cycle(const Graph *G, const int *cycle, int ncycle)
{
    int n = G->n;

    if(ncycle != n)
        return 0;

    char seen[MAXN] = {0};

    for(int i = 0; i < n; ++i){
        int v = cycle[i] - 1;

        if (seen[v])
            return 0;

        seen[v] = 1;
    }

    for (int i = 0; i < n; ++i){
        int a = cycle[i] - 1;
        int b = cycle[(i + 1) % n] - 1;

        if (!G->adj[a][b])
            return 0;
    }

    return 1;
}

static void inverse_perm(int n, const int *pi, int *invpi)
{
    for(int i = 0; i < n; ++i)
        invpi[i] = -1;

    for(int old = 0; old < n; ++old){
        int newi = pi[old];
        invpi[newi] = old;
    }
}

static void permute_graph(const Graph *G, Graph *Gp, const int *pi)
{
    int n = G->n;

    Gp->n = n;
    Gp->m = G->m;

    for(int i = 0; i < n; ++i)
        for(int j = 0; j < n; ++j)
            Gp->adj[i][j] = 0;

    int *invpi = malloc(sizeof(int) * n);

    if(!invpi){
        perror("malloc");
        exit(1);
    }

    inverse_perm(n, pi, invpi);

    for(int i = 0; i < n; ++i){
        int old_i = invpi[i];

        for(int j = 0; j < n; ++j){
            int old_j = invpi[j];

            if(G->adj[old_i][old_j])
                Gp->adj[i][j] = 1;
        }
    }

    free(invpi);
}

static void permute_cycle(const int *cycle, int n, const int *pi, int *newcycle)
{
    for(int i = 0; i < n; ++i)
        newcycle[i] = pi[cycle[i] - 1] + 1;
}

static void random_perm(int n, int *pi)
{
    for(int i = 0; i < n; ++i)
        pi[i] = i;

    for(int i = n - 1; i >= 1; --i){
        int j = rand() % (i + 1);
        int tmp = pi[i];

        pi[i] = pi[j];
        pi[j] = tmp;
    }
}

static void create_commits(const Graph *Gp, uint64_t nonce[MAXN][MAXN], uint64_t commit[MAXN][MAXN])
{
    int n = Gp->n;

    for(int i = 0; i < n; ++i)
        for(int j = 0; j < n; ++j){
            nonce[i][j] = rand64();

            uint64_t mask = (Gp->adj[i][j] ? MASK_EDGE : MASK_NOEDGE);

            commit[i][j] = nonce[i][j] ^ mask;
        }
}

static int check_commit(uint64_t nonce, uint64_t commit, int edge_bool)
{
    uint64_t mask = (edge_bool ? MASK_EDGE : MASK_NOEDGE);

    return (nonce ^ mask) == commit;
}

static int run_round(const Graph *G, const int *ham_cycle, int n, int round_id)
{
    printf("=== Round %d ===\n", round_id);

    int *pi = malloc(sizeof(int) * n);

    if(!pi){
        perror("malloc");
        exit(1);
    }

    random_perm(n, pi);

    Graph Gp;

    permute_graph(G, &Gp, pi);

    uint64_t (*nonce)[MAXN] = malloc(sizeof(uint64_t) * MAXN * MAXN);
    uint64_t (*commit)[MAXN] = malloc(sizeof(uint64_t) * MAXN * MAXN);

    if(!nonce || !commit){
        perror("malloc");
        exit(1);
    }

    create_commits(&Gp, nonce, commit);
    printf("Prover: отправлены коммиты G' (сокращённо first rows):\n");

    for(int i = 0; i < n && i < 6; ++i){
        for(int j = 0; j < n && j < 8; ++j)
            printf("%016llx ", (unsigned long long)commit[i][j]);

        if(n > 8)
            printf("... ");

        printf("\n");
    }

    if(n > 6)
        printf("... (остальные скрыты)\n");

    int b = rand() & 1;

    printf("Verifier: выбирает бит b = %d\n", b);

    if(b == 0){
        printf("Prover раскрывает пермутацию pi (old->new) [1-based new indices]:\n");

        for(int i = 0; i < n; ++i)
            printf("%d ", pi[i] + 1);

        printf("\n");

        int *invpi = malloc(sizeof(int) * n);

        if(!invpi){
            perror("malloc");
            exit(1);
        }

        inverse_perm(n, pi, invpi);

        int test = 1;

        for(int i = 0; i < n && test; ++i)
            for(int j = 0; j < n; ++j){
                int expect = G->adj[invpi[i]][invpi[j]];

                if (Gp.adj[i][j] != expect){
                    test = 0;
                    break;
                }
            }

        free(invpi);

        if(!test){
            printf("Verifier: тест изоморфизма не пройден\n");
            free(pi);
            free(nonce);
            free(commit);

            return 0;
        }

        for(int i = 0; i < n && test; ++i)
            for(int j = 0; j < n; ++j){
                int edge = Gp.adj[i][j];

                if(!check_commit(nonce[i][j], commit[i][j], edge)){
                    test = 0;
                    break;
                }
            }

        if(!test){
            printf("Verifier: проверка коммитов не пройдена\n");
            free(pi);
            free(nonce);
            free(commit);

            return 0;
        }

        printf("Verifier: раскрытие пермутации и коммитов — Round OK\n");
    }else{
        int *cycle_image = malloc(sizeof(int) * n);

        if (!cycle_image){
            perror("malloc");
            exit(1);
        }

        permute_cycle(ham_cycle, n, pi, cycle_image);
        printf("Prover раскрывает образ гамильтонова цикла в G' (1-based):\n");

        for (int i = 0; i < n; ++i)
            printf("%d ", cycle_image[i]);

        printf("\n");

        int test = 1;

        for(int i = 0; i < n; ++i){
            int a = cycle_image[i] - 1;
            int bidx = cycle_image[(i + 1) % n] - 1;

            if(!Gp.adj[a][bidx]){
                test = 0;
                break;
            }

            if(!check_commit(nonce[a][bidx], commit[a][bidx], 1)){
                test = 0;
                break;
            }
        }

        free(cycle_image);

        if(!test){
            printf("Verifier: проверка образа цикла не прошла\n");
            free(pi);
            free(nonce);
            free(commit);

            return 0;
        }
        printf("Verifier: образ цикла и соответствующие коммиты — Round OK\n");
    }

    free(pi);
    free(nonce);
    free(commit);

    return 1;
}

static int run_protocol(const char *graph_file, const char *cycle_file, int rounds)
{
    Graph G;

    if(read_graph_strict(graph_file, &G) != 0)
        return -1;

    if(G.n > MAXN){
        fprintf(stderr, "n too large\n");
        return -1;
    }

    int *cycle = malloc(sizeof(int) * G.n);

    if(!cycle){
        perror("malloc cycle");
        return -1;
    }

    if(read_cycle_strict(cycle_file, cycle, G.n) != 0){
        free(cycle);
        return -1;
    }

    if(!validate_cycle(&G, cycle, G.n)){
        fprintf(stderr, "Given cycle is NOT a Hamiltonian cycle of the graph. Aborting.\n");
        free(cycle);

        return -1;
    }else{
        printf("Cycle successfully validated as Hamiltonian.\n");
        printf("Graph: n=%d m=%d\n", G.n, G.m);
        printf("Cycle (first 20 entries or all): ");

        for(int i = 0; i < G.n && i < 20; ++i)
            printf("%d ", cycle[i]);

        if (G.n > 20)
            printf("... ");

        printf("\n");
    }

    int success = 1;

    for(int r = 1; r <= rounds; ++r){
        int ok = run_round(&G, cycle, G.n, r);

        if (!ok){
            printf("Round %d failed — prover detected as cheating\n", r);
            success = 0;
            break;
        }
    }

    if(success){
        double prob = pow(2.0, -(double)rounds);
        printf("\nAll %d rounds passed. Verifier accepts the proof\n", rounds);
        printf("Soundness (probability that a cheating prover is accepted) = 2^{-%d} ≈ %.6e\n", rounds, prob);
    }else{
        printf("\nProtocol aborted: verification failed.\n");
    }

    free(cycle);

    return success ? 0 : -1;
}

int main(int argc, char **argv)
{
    if(argc < 2)
        return 1;

    srand((unsigned)time(NULL) ^ (unsigned)getpid());

    if(strcmp(argv[1], "gen") == 0){
        if(argc != 6)
            return 1;

        int n = atoi(argv[2]);
        int m = atoi(argv[3]);
        const char *out_graph = argv[4];
        const char *out_cycle = argv[5];

        return generate_graph_with_cycle(n, m, out_graph, out_cycle) == 0 ? 0 : 1;
    }else if(strcmp(argv[1], "prove") == 0){
        if(argc != 5)
            return 1;

        const char *graph_file = argv[2];
        const char *cycle_file = argv[3];
        int rounds = atoi(argv[4]);

        if(rounds <= 0)
            rounds = 20;

        return run_protocol(graph_file, cycle_file, rounds);
    }

    return 0;
}