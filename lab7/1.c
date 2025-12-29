#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define COUNT_ABONENT 2
#define PRIME_MIN 10000
#define PRIME_MAX 50000

long long quick_degree(long long a, long long x, long long p) {
    long long y = 1;
    a %= p;

    while (x > 0) {
        if (x & 1)
            y = (y * a) % p;
        a = (a * a) % p;
        x >>= 1;
    }

    return y;
}

long long pherma(long long p, long long a) {
    if (a > p)
        return -1;
    if (quick_degree(a, p - 1, p) == 1)
        return p;
    return -1;
}

int is_prime(long long p) {
    if (p < 2)
        return 0;

    int bases[] = {2, 3, 5, 7, 11};
    int n = sizeof(bases) / sizeof(bases[0]);

    for (int i = 0; i < n; ++i) {
        if (bases[i] >= p)
            break;

        if (pherma(p, bases[i]) == -1)
            return 0;
    }

    return 1;
}

long long vernam(int abonent, long long *K, long long m)
{
    return K[abonent] ^ m;
}

int main() {
    srand(time(NULL));

    long long K[COUNT_ABONENT];
    char in[64], out[64];
    long long p;

    do {
        p = PRIME_MIN + rand() % (PRIME_MAX - PRIME_MIN);
    } while (!is_prime(p));

    long long g = 2 + rand() % (p - 3);;
    long long Xa = rand() % (p - 2) + 1;
    long long Xb = rand() % (p - 2) + 1;
    long long A_pub = quick_degree(g, Xa, p);
    long long B_pub = quick_degree(g, Xb, p);

    K[0] = quick_degree(B_pub, Xa, p);
    K[1] = quick_degree(A_pub, Xb, p);

    printf("p = %lld\n", p);
    printf("g = %lld\n", g);
    printf("Xa = %lld, Xb = %lld\n", Xa, Xb);
    printf("K = %lld\n\n", K[0]);
    printf("Введите имя входного файла: ");
    scanf("%s", in);
    printf("Введите имя выходного файла: ");
    scanf("%s", out);

    FILE *fin = fopen(in, "rb");
    FILE *fout = fopen(out, "wb");

    if (!fin || !fout)
        return -1;

    int symbol;

    while((symbol = fgetc(fin)) != EOF) {
        long long enc = vernam(0, K, symbol);
        long long dec = vernam(1, K, enc);
        fputc((char)dec, fout);
    }

    fclose(fin);
    fclose(fout);

    return 0;
}