#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define SIZE_STEP 4

long long gcd(long long a, long long b)
{
    return (b == 0) ? a : gcd(b, a % b);
}

long long quick_degree(long long a, long long x, long long p)
{
    long long y = 1;
    a = a % p;

    while (x > 0)
    {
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

    for (int i = 0; i < n; ++i)
    {
        if (bases[i] >= p)
            break;

        if (pherma(p, bases[i]) == -1)
            return 0;
    }

    return 1;
}

long long mod_inverse(long long a, long long m)
{
    long long m0 = m, t, q;
    long long x0 = 0, x1 = 1;

    if (m == 1)
        return 0;

    while (a > 1)
    {
        q = a / m;
        t = m;
        m = a % m, a = t;
        t = x0;
        x0 = x1 - q * x0;
        x1 = t;
    }

    if (x1 < 0)
        x1 += m0;

    return x1;
}

long long shamir(long long m, long long Ca, long long Da, long long Cb, long long Db, long long p)
{
    long long arr[SIZE_STEP] = {Ca, Cb, Da, Db};
    long long x = m;

    for (size_t n = 0; n < SIZE_STEP; n++)
        x = quick_degree(x, arr[n], p) % p;

    return x;
}

int main()
{
    srand(time(NULL));

    long long p;

    do {
        p = rand() % 500 + 257;
    } while (!is_prime(p));

    long long m = rand() % p;
    long long Ca, Da, Cb, Db;

    do {
        Ca = rand() % (p - 2) + 2;
    } while (gcd(Ca, p - 1) != 1);

    Da = mod_inverse(Ca, p - 1);

    do {
        Cb = rand() % (p - 2) + 2;
    } while (gcd(Cb, p - 1) != 1);

    Db = mod_inverse(Cb, p - 1);

    printf("Ca = %lld\nDa = %lld\nCb = %lld\nDb = %lld\n", Ca, Da, Cb, Db);
    printf("p = %lld\nm = %lld\n", p, m);
    printf("shamir = %lld\n\n", shamir(m, Ca, Da, Cb, Db, p));

    char in[256], out[256];

    printf("Введите имя входного файла: ");
    scanf("%s", in);
    printf("Введите имя выходного файла: ");
    scanf("%s", out);

    FILE *fin = fopen(in, "wb");

    if (!fin) {
        printf("Ошибка: не удалось открыть входной файл %s\n", in);
        return -1;
    }

    FILE *fout = fopen(out, "wb");

    if (!fout) {
        printf("Ошибка: не удалось открыть выходной файл %s\n", out);
        fclose(fin);
        return -1;
    }

    int c;

    while ((c = fgetc(fin)) != EOF) {
        unsigned char enc = (unsigned char)shamir(c, Ca, Da, Cb, Db, p);
        fputc(enc, fout);
    }

    fclose(fin);
    fclose(fout);

    return 0;
}