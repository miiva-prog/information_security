#include <stdio.h>
#include <string.h>
#include <openssl/sha.h>

void rsa_sign_byte(unsigned char byte, unsigned long d, unsigned long n, unsigned long *signature)
{
    unsigned long result = 1;

    for (unsigned long i = 0; i < d; i++)
        result = (result * byte) % n;

    *signature = result;
}

void rsa_verify_byte(unsigned long s, unsigned long e, unsigned long n, unsigned char *byte)
{
    unsigned long result = 1;

    for (unsigned long i = 0; i < e; i++)
        result = (result * s) % n;

    *byte = (unsigned char)result;
}

int main(int argc, char *argv[])
{
    if (argc < 3)
        return -1;

    unsigned long p = 61, q = 53, n = p * q;
    unsigned long phi = (p - 1) * (q - 1);
    unsigned long e = 17, d = 2753;
    unsigned char hash[SHA256_DIGEST_LENGTH];
    FILE *f = fopen(argv[2], "rb");

    if(!f){
        perror("File open error");
        return 1;
    }

    SHA256_CTX ctx;

    SHA256_Init(&ctx);

    unsigned char buf[1024];
    size_t bytes;

    while((bytes = fread(buf, 1, sizeof(buf), f)) != 0)
        SHA256_Update(&ctx, buf, bytes);

    SHA256_Final(hash, &ctx);
    fclose(f);

    if(strcmp(argv[1], "sign") == 0){
        FILE *out = fopen("signature.sig", "wb");

        if(!out){
            perror("Cannot write signature");
            return 1;
        }

        unsigned long sig[SHA256_DIGEST_LENGTH];

        for(int i = 0; i < SHA256_DIGEST_LENGTH; i++)
            rsa_sign_byte(hash[i], d, n, &sig[i]);

        fwrite(sig, sizeof(sig), 1, out);
        fclose(out);
        printf("Signature saved to signature.sig\n");
    }else if (strcmp(argv[1], "verify") == 0){
        FILE *in = fopen("signature.sig", "rb");
        if(!in){
            perror("Cannot open signature.sig");
            return 1;
        }

        unsigned long sig[SHA256_DIGEST_LENGTH];

        fread(sig, sizeof(sig), 1, in);
        fclose(in);

        unsigned char recovered[SHA256_DIGEST_LENGTH];

        for(int i = 0; i < SHA256_DIGEST_LENGTH; i++)
            rsa_verify_byte(sig[i], e, n, &recovered[i]);

        if(memcmp(recovered, hash, SHA256_DIGEST_LENGTH) == 0)
            printf("Signature verified successfully!\n");
        else
            printf("Signature is invalid!\n");
    }

    return 0;
}