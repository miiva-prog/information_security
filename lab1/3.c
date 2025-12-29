#include <stdio.h>
#include <time.h>
#include <math.h>
#include <stdlib.h>

long long pherma(long long p, long long a)
{
    if(a > p)
        return -1;

    return ((long long)pow(a,p - 1) % p == 1) ? p : -1;
}

int is_prime(long long p)
{
    if (p < 2)
        return 0;

    int bases[] = {2, 3, 5, 7, 11};

    for (int i = 0; i < sizeof(bases) / sizeof(bases[0]); i++) {
        if (bases[i] >= p)
            break;

        if (pherma(p, bases[i]) == -1)
            return 0;
    }

    return 1;
}

long long gcd(long long a, long long b, long long *x, long long *y)
{
    if (b == 0){
        *x = 1;
        *y = 0;
        return a;
    }

    long long x1, y1;
    long long g = gcd(b, a % b, &x1, &y1);

    *x = y1;
    *y = x1 - (a / b) * y1;

    return g;
}

long long gcd_gen(long long *x, long long *y)
{
    long long a, b;

    a = rand() % RAND_MAX;
    b = rand() % RAND_MAX;

    if (b == 0){
        *x = 1;
        *y = 0;
        return a;
    }

    long long x1, y1;
    long long g = gcd(b, a % b, &x1, &y1);

    *x = y1;
    *y = x1 - (a / b) * y1;

    return g;
}

long long gcd_gen_simple(long long *x, long long *y)
{
    long long a, b;

    a = rand() % 1002;
    b = rand() % 1002;

    while(!is_prime(a))
        a = rand() % 1002;

    while(!is_prime(b))
        b = rand() % 1002;

    if (b == 0){
        *x = 1;
        *y = 0;
        return a;
    }

    long long x1, y1;
    long long g = gcd(b, a % b, &x1, &y1);

    *x = y1;
    *y = x1 - (a / b) * y1;

    return g;
}

int main()
{
    srand(time(NULL));

    long long a, b, x, y;

    printf("a -> ");
    scanf("%lld",&a);
    printf("b -> ");
    scanf("%lld",&b);

    long long g = gcd(a, b, &x, &y);
    printf("g = %lld, x = %lld, y = %lld\n", g, x, y);

    g = gcd_gen(&x,&y);
    printf("g = %lld, x = %lld, y = %lld\n", g, x, y);

    g = gcd_gen_simple(&x,&y);
    printf("g = %lld, x = %lld, y = %lld\n", g, x, y);

    return 0;
}