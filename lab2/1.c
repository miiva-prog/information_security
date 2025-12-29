#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

typedef struct {
    long long value;
    long long index;
} Pair;

long long quick_degree(long long a, long long x, long long p)
{
    long long y = 1;

    a = a % p;

    while (x > 0) {
        if (x % 2 == 1)
            y = (y * a) % p;

        a = (a * a) % p;
        x /= 2;
    }

    return y;
}

long long search(Pair *arr, long long size, long long val)
{
    for (long long i = 0; i < size; i++)
        if (arr[i].value == val)
            return arr[i].index;

    return -1;
}

long long step(long long a, long long y, long long p)
{
    long long m = (long long)ceil(sqrt(p - 1));
    Pair *baby = malloc(m * sizeof(Pair));

    if (!baby)
        return -1;

    for(long long j = 0; j < m; j++) {
        baby[j].value = quick_degree(a, j, p);
        baby[j].index = j;
    }

    long long am = quick_degree(a, (p - 1) - m, p);
    long long cur = y;

    for (long long i = 0; i < m; i++) {
        long long j = search(baby, m, cur);

        if (j != -1) {
            free(baby);
            return i * m + j;
        }

        cur = (cur * am) % p;
    }

    free(baby);

    return -1;
}

int main()
{
    printf("%lld\n",step(2,9,23));

    return 0;
}