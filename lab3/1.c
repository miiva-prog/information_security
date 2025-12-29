#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

long long quick_degree(long long a, long long x, long long p)
{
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

    for (int i = 0; i < n; ++i) {
        if (bases[i] >= p) break;
        if (pherma(p, bases[i]) == -1) return 0;
    }

    return 1;
}

int main()
{
    srand(time(NULL));

    long long p = rand() % 10000;
    long long g = rand() % 10000;
    long long Xa = rand() % 10000;
    long long Xb = rand() % 10000;

    while (is_prime(p) != 1)
        p = rand() % 10000;

    long long A_pub = quick_degree(g, Xa, p); // A = g^Xa mod p
    long long B_pub = quick_degree(g, Xb, p); // B = g^Xb mod p
    long long sharedA = quick_degree(A_pub, Xb, p); // A^Xb mod p
    long long sharedB = quick_degree(B_pub, Xa, p); // B^Xa mod p

    printf("p = %lld\n", p);
    printf("g = %lld\n", g);
    printf("Xa = %lld\n", Xa);
    printf("Xb = %lld\n", Xb);
    printf("A = g^Xa mod p = %lld\n", A_pub);
    printf("B = g^Xb mod p = %lld\n", B_pub);
    printf("(A^Xb mod p) = %lld\n", sharedA);
    printf("(B^Xa mod p) = %lld\n", sharedB);

    if (sharedA == sharedB) {
        printf("общий секрет совпадает.\n");
    } else {
        printf("Общий секрет не совпадает!\n");
    }

    // printf("p g Xa Xb: ");

    // if (scanf("%lld %lld %lld %lld", p, g, Xa, Xb) != 4) {
    //     printf("Ошибка ввода. Программа завершает работу.\n");
    //     exit(1);
    // }

    // A_pub = quick_degree(g, Xa, p); // A = g^Xa mod p
    // B_pub = quick_degree(g, Xb, p); // B = g^Xb mod p
    // sharedA = quick_degree(A_pub, Xb, p); // A^Xb mod p
    // sharedB = quick_degree(B_pub, Xa, p); // B^Xa mod p

    return 0;
}
