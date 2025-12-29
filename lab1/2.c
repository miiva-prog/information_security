#include <stdio.h>
#include <math.h>

long long pherma(long long p, long long a)
{
    if(a > p)
        return -1;

    return ((long long)pow(a,p - 1) % p == 1) ? p : -1;
}

int main()
{
    printf("%lld\n",pherma(13,9));

    return 0;
}