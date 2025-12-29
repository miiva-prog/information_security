#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define COUNT_ABONENT 2

long long quick_degree(long long a, long long x, long long p)
{
    long long y = 1;
    a = a % p;

    while (x > 0){
        if (x % 2 == 1)
            y = (y * a) % p;

        a = (a * a) % p;
        x /= 2;
    }

    return y;
}

long long pherma(long long p, long long a)
{
    if (a > p)
        return -1;

    if (quick_degree(a, p - 1, p) == 1)
        return p;

    return -1;
}

int is_prime(long long p)
{
    if (p < 2)
        return 0;

    int bases[] = {2, 3, 5, 7, 11};
    int n = sizeof(bases) / sizeof(bases[0]);

    for(int i = 0; i < n; ++i){
        if (bases[i] >= p)
            break;

        if (pherma(p, bases[i]) == -1)
            return 0;
    }

    return 1;
}

long long el_gamal(int abonent,long long p,long long m,long long g,long long *C,long long k)
{
    long long D,r = 0,e = 0;

    D = quick_degree(g, C[abonent], p) % p;
    r = quick_degree(g, k, p) % p;
    e = m * quick_degree(D, k, p) % p;

    return e * quick_degree(r, p - 1 - C[abonent], p) % p;
}

int main()
{
    srand(time(NULL));

    long long p, g, Cb, Db;

    do {
        p = rand() % 100 + 50;
    } while (!is_prime(p));

    g = 2 + rand() % (p - 3);
    Db = 1 + rand() % (p - 2);
    Cb = quick_degree(g, Db, p);

    printf("P=%lld\nG=%lld\nDb=%lld\nCb=%lld\n", p, g, Db, Cb);

    long long C[COUNT_ABONENT];

    C[0] = Db;
    C[1] = Cb;

    char file_in[25],file_enc[25],file_out[25];

    printf("file in -> ");
    scanf("%s",file_in);
    printf("file enc -> ");
    scanf("%s",file_enc);
    printf("file out -> ");
    scanf("%s",file_out);

    FILE *in = fopen(file_in, "rb");
    FILE *enc = fopen(file_enc, "wb");
    FILE *dec = fopen(file_out, "wb");

    if (!in || !enc || !dec)
        return 1;

    int ch;

    while ((ch = fgetc(in)) != EOF) {
        long long m = (unsigned char)ch;
        long long k = 1 + rand() % (p - 2);
        long long enc_m = el_gamal(1, p, m, g, C, k);

        fwrite(&enc_m, sizeof(long long), 1, enc);

        long long dec_m = el_gamal(0, p, enc_m, g, C, k);

        fputc((unsigned char)dec_m, dec);
    }

    fclose(in);
    fclose(enc);
    fclose(dec);

    return 0;
}