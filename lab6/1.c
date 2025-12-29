#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define COUNT_ABONENT 2

long long gcd(long long a, long long b) {
    return (b == 0) ? a : gcd(b, a % b);
}

long long quick_degree(long long a, long long x, long long p) {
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

int is_prime(long long p) {
    if (p < 2) return 0;
    for (long long i = 2; i * i <= p; i++)
        if (p % i == 0)
            return 0;
    return 1;
}

long long gen_prime() {
    long long p;
    do {
        p = rand() % 200 + 50;
    } while (!is_prime(p));
    return p;
}

long long mod_inverse(long long a, long long m) {
    long long m0 = m, x0 = 0, x1 = 1;
    while (a > 1) {
        long long q = a / m;
        long long t = m;
        m = a % m;
        a = t;
        t = x0;
        x0 = x1 - q * x0;
        x1 = t;
    }
    if (x1 < 0)
        x1 += m0;
    return x1;
}

long long RSA(int abonent, long long m, long long *D, long long p, long long q, long long *N) {
    return quick_degree(m, D[abonent], p * q);
}

int main() {
    srand(time(NULL));

    long long D[COUNT_ABONENT];
    long long N[COUNT_ABONENT];
    long long p, q, phi;

    p = gen_prime();
    q = gen_prime();

    long long n = p * q;
    phi = (p - 1) * (q - 1);

    D[0] = 3;

    while (gcd(D[0], phi) != 1) D[0]++;

    D[1] = mod_inverse(D[0], phi);
    N[0] = N[1] = n;

    printf("p = %lld, q = %lld\n", p, q);
    printf("phi = %lld\n", phi);
    printf("e = %lld, d = %lld, n = %lld\n", D[0], D[1], n);

    char in[30],out[30];

    printf("file in ->");
    scanf("%s",in);
    printf("file out ->");
    scanf("%s",out);

    FILE *fin = fopen(in, "r");
    FILE *fout = fopen(out, "w");

    if (!fin || !fout)
        return -1;

    int symbol;

    while ((symbol = fgetc(fin)) != EOF) {
        long long enc = RSA(0, symbol, D, p, q, N);
        long long dec = RSA(1, enc, D, p, q, N);
        fputc((char)dec, fout);
    }

    fclose(fin);
    fclose(fout);

    return 0;
}