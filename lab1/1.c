#include <stdio.h>
#include <math.h>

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

int main()
{
    printf("%lld\n",quick_degree(5,0,13));

    return 0;
}