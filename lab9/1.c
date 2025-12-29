#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/bn.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <openssl/rand.h>

static int write_bignum_hex(FILE *f, const char *label, const BIGNUM *bn)
{
    char *hex = BN_bn2hex(bn);
    if (!hex)
        return 0;
    fprintf(f, "%s:%s\n", label, hex);
    OPENSSL_free(hex);
    return 1;
}

static BIGNUM *read_bignum_hex_line(const char *line)
{
    const char *p = strchr(line, ':');

    if (!p)
        return NULL;

    p++;

    while (*p == ' ' || *p == '\t')
        p++;

    size_t len = strlen(p);

    while (len && (p[len - 1] == '\n' || p[len - 1] == '\r'))
        len--;
    char *hex = malloc(len + 1);
    if (!hex)
        return NULL;
    memcpy(hex, p, len);
    hex[len] = 0;
    BIGNUM *bn = NULL;
    if (!BN_hex2bn(&bn, hex)){
        free(hex);
        return NULL;
    }
    free(hex);
    return bn;
}

static int load_keyfile(const char *fname, BIGNUM **p, BIGNUM **g, BIGNUM **x, BIGNUM **y)
{
    FILE *f = fopen(fname, "r");

    if (!f)
        return 0;

    char buf[4096];

    *p = *g = *x = *y = NULL;

    while (fgets(buf, sizeof(buf), f)){
        if (strncmp(buf, "p:", 2) == 0){
            if (*p)
                BN_free(*p);
            *p = read_bignum_hex_line(buf);
        }else if (strncmp(buf, "g:", 2) == 0){
            if (*g)
                BN_free(*g);
            *g = read_bignum_hex_line(buf);
        }else if (strncmp(buf, "x:", 2) == 0){
            if (*x)
                BN_free(*x);
            *x = read_bignum_hex_line(buf);
        }else if (strncmp(buf, "y:", 2) == 0){
            if (*y)
                BN_free(*y);
            *y = read_bignum_hex_line(buf);
        }
    }

    fclose(f);

    return (*p && *g && *y) ? 1 : 0;
}

static int save_keyfile(const char *fname, const BIGNUM *p, const BIGNUM *g, const BIGNUM *x, const BIGNUM *y)
{
    FILE *f = fopen(fname, "w");

    if(!f)
        return 0;

    if(!write_bignum_hex(f, "p", p)){
        fclose(f);
        return 0;
    }

    if(!write_bignum_hex(f, "g", g)){
        fclose(f);
        return 0;
    }

    if(x){
        if(!write_bignum_hex(f, "x", x)){
            fclose(f);
            return 0;
        }
    }

    if(!write_bignum_hex(f, "y", y)){
        fclose(f);
        return 0;
    }

    fclose(f);

    return 1;
}

static int hash_file_sha256(const char *fname, unsigned char out[32])
{
    FILE *f = fopen(fname, "rb");

    if (!f)
    {
        perror("open infile");
        return 0;
    }

    EVP_MD_CTX *md = EVP_MD_CTX_new();

    if (!md){
        fclose(f);
        return 0;
    }

    if (EVP_DigestInit_ex(md, EVP_sha256(), NULL) != 1){
        EVP_MD_CTX_free(md);
        fclose(f);
        return 0;
    }

    unsigned char buf[4096];
    size_t n;

    while ((n = fread(buf, 1, sizeof(buf), f)) > 0){
        if (EVP_DigestUpdate(md, buf, n) != 1){
            EVP_MD_CTX_free(md);
            fclose(f);
            return 0;
        }
    }

    unsigned int outlen = 0;
    if (EVP_DigestFinal_ex(md, out, &outlen) != 1){
        EVP_MD_CTX_free(md);
        fclose(f);
        return 0;
    }

    EVP_MD_CTX_free(md);
    fclose(f);

    return outlen == 32;
}

static int sen_safe_prime(const BIGNUM *p, const BIGNUM *q, BIGNUM **g_out, BN_CTX *ctx)
{
    BIGNUM *h = BN_new();
    BIGNUM *cand = BN_new();
    BIGNUM *res = BN_new();
    BIGNUM *two = BN_new();

    if (!h || !cand || !res || !two)
        goto err;

    BN_set_word(two, 2);

    BIGNUM *p_minus_2 = BN_new();

    if (!p_minus_2)
        goto err;

    if (!BN_copy(p_minus_2, p))
        goto err;

    if (!BN_sub_word(p_minus_2, 2))
        goto err;

    for (int tries = 0; tries < 50000; ++tries){
        if (!BN_rand_range(h, p_minus_2))
            goto err;

        if (!BN_add_word(h, 2))
            goto err;

        if (!BN_mod(cand, h, p, ctx))
            goto err;

        if (!BN_mod_exp(res, cand, two, p, ctx))
            goto err;

        if (BN_is_one(res))
            continue;

        if (!BN_mod_exp(res, cand, q, p, ctx))
            goto err;

        if (BN_is_one(res))
            continue;

        *g_out = BN_dup(cand);
        BN_free(h);
        BN_free(cand);
        BN_free(res);
        BN_free(two);
        BN_free(p_minus_2);

        return (*g_out != NULL);
    }

err:
    BN_free(h);
    BN_free(cand);
    BN_free(res);
    BN_free(two);
    BN_free(p_minus_2);

    return 0;
}

static int genkey(int bits, const char *keyfile)
{
    int ok = 0;
    BN_CTX *ctx = BN_CTX_new();
    if (!ctx)
    {
        fprintf(stderr, "BN_CTX_new failed\n");
        return 0;
    }

    BIGNUM *p = BN_new();
    BIGNUM *q = BN_new();

    if (!p || !q){
        fprintf(stderr, "BN_new failed\n");
        goto end;
    }

    printf("Generating %d-bit safe prime p (this may take a while)...\n", bits);

    if (!BN_generate_prime_ex(p, bits, 1, NULL, NULL, NULL)){
        fprintf(stderr, "BN_generate_prime_ex failed\n");
        goto end;
    }

    if (!BN_copy(q, p)){
        fprintf(stderr, "BN_copy failed\n");
        goto end;
    }

    if (!BN_sub_word(q, 1))
        goto end;

    if (!BN_rshift1(q, q))
        goto end;

    BIGNUM *g = NULL;

    if (!sen_safe_prime(p, q, &g, ctx)){
        fprintf(stderr, "Failed to find generator g\n");
        goto end;
    }

    BIGNUM *x = BN_new();
    BIGNUM *y = BN_new();
    BIGNUM *p_minus_2 = BN_new();

    if (!x || !y || !p_minus_2)
        goto end;

    if (!BN_copy(p_minus_2, p))
        goto end;

    if (!BN_sub_word(p_minus_2, 2))
        goto end;

    if (!BN_rand_range(x, p_minus_2))
        goto end;

    if (!BN_add_word(x, 1))
        goto end;

    if (!BN_mod_exp(y, g, x, p, ctx)){
        fprintf(stderr, "BN_mod_exp failed\n");
        goto end;
    }

    if (!save_keyfile(keyfile, p, g, x, y)){
        fprintf(stderr, "Failed to save keyfile\n");
        goto end;
    }

    printf("Keys generated and saved to %s\n", keyfile);

    ok = 1;

end:
    if (p)
        BN_free(p);
    if (q)
        BN_free(q);
    if (g)
        BN_free(g);
    if (x)
        BN_free(x);
    if (y)
        BN_free(y);
    if (p_minus_2)
        BN_free(p_minus_2);
    if (ctx)
        BN_CTX_free(ctx);
    return ok;
}

static int save_signature(const char *sigfile, const BIGNUM *r, const BIGNUM *s)
{
    FILE *f = fopen(sigfile, "w");
    if (!f)
    {
        perror("create sigfile");
        return 0;
    }
    fprintf(f, "hash:SHA256\n");
    if (!write_bignum_hex(f, "r", r))
    {
        fclose(f);
        return 0;
    }
    if (!write_bignum_hex(f, "s", s))
    {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

static int load_signature(const char *sigfile, BIGNUM **r, BIGNUM **s)
{
    FILE *f = fopen(sigfile, "r");
    if (!f)
    {
        perror("open sigfile");
        return 0;
    }
    char buf[4096];
    *r = *s = NULL;
    while (fgets(buf, sizeof(buf), f))
    {
        if (strncmp(buf, "r:", 2) == 0)
        {
            if (*r)
                BN_free(*r);
            *r = read_bignum_hex_line(buf);
        }
        else if (strncmp(buf, "s:", 2) == 0)
        {
            if (*s)
                BN_free(*s);
            *s = read_bignum_hex_line(buf);
        }
    }
    fclose(f);
    return (*r && *s) ? 1 : 0;
}

/* Подписать файл infile, используя ключи в keyfile (должен содержать x).
   Записывает подпись в sigfile. */
static int sign_file(const char *keyfile, const char *infile, const char *sigfile)
{
    BIGNUM *p = NULL, *g = NULL, *x = NULL, *y = NULL;

    if (!load_keyfile(keyfile, &p, &g, &x, &y)){
        fprintf(stderr, "Failed to load keyfile or missing x (private)\n");
        return 0;
    }

    if (!x){
        fprintf(stderr, "Private key x missing in keyfile\n");
        return 0;
    }

    BN_CTX *ctx = BN_CTX_new();

    if (!ctx){
        fprintf(stderr, "BN_CTX_new failed\n");
        return 0;
    }

    unsigned char hash[32];

    if (!hash_file_sha256(infile, hash))
    {
        fprintf(stderr, "Failed to hash file\n");
        goto err;
    }

    /* представляем хеш как BIGNUM H */
    BIGNUM *H = BN_bin2bn(hash, 32, NULL);
    if (!H)
    {
        fprintf(stderr, "BN_bin2bn failed\n");
        goto err;
    }

    /* будем работать по модулю (p-1) для s */
    BIGNUM *pm1 = BN_new();
    if (!pm1)
        goto err;
    if (!BN_copy(pm1, p))
        goto err;
    if (!BN_sub_word(pm1, 1))
        goto err;

    BIGNUM *k = BN_new();
    BIGNUM *r = BN_new();
    BIGNUM *s = BN_new();
    BIGNUM *tmp = BN_new();
    if (!k || !r || !s || !tmp)
        goto err;

    /* выбрать случайное k, 1 <= k <= p-2, и gcd(k, p-1) = 1 */
    BIGNUM *gcd = BN_new();
    BIGNUM *p_minus_1 = BN_new();
    if (!gcd || !p_minus_1)
        goto err;
    if (!BN_copy(p_minus_1, pm1))
        goto err;

    BIGNUM *p_minus_2 = BN_new();
    if (!p_minus_2)
        goto err;
    if (!BN_copy(p_minus_2, p))
        goto err;

    if (!BN_sub_word(p_minus_2, 2))
        goto err;

    int found = 0;
    for (int tries = 0; tries < 10000 && !found; ++tries){
        if (!BN_rand_range(k, p_minus_2))
            goto err; // [0, p-3]
        if (!BN_add_word(k, 1))
            goto err; // [1, p-2]
        if (!BN_gcd(gcd, k, p_minus_1, ctx))
            goto err;
        if (BN_is_one(gcd))
            found = 1;
    }

    if (!found){
        fprintf(stderr, "Failed to find suitable k\n");
        goto err;
    }

    /* r = g^k mod p */
    if (!BN_mod_exp(r, g, k, p, ctx)){
        fprintf(stderr, "BN_mod_exp r failed\n");
        goto err;
    }
    /* s = k^{-1} * (H - x*r mod (p-1)) mod (p-1) */
    /* tmp = x * r mod (p-1) */
    if (!BN_mod_mul(tmp, x, r, p_minus_1, ctx)){
        fprintf(stderr, "BN_mod_mul failed\n");
        goto err;
    }
    /* tmp = H - tmp mod (p-1) */
    if (!BN_mod_sub(tmp, H, tmp, p_minus_1, ctx)){
        fprintf(stderr, "BN_mod_sub failed\n");
        goto err;
    }

    /* k_inv = k^{-1} mod (p-1) */
    BIGNUM *k_inv = BN_mod_inverse(NULL, k, p_minus_1, ctx);
    if (!k_inv)
    {
        fprintf(stderr, "BN_mod_inverse failed (k not invertible?)\n");
        goto err;
    }

    if (!BN_mod_mul(s, k_inv, tmp, p_minus_1, ctx))
    {
        fprintf(stderr, "BN_mod_mul for s failed\n");
        BN_free(k_inv);
        goto err;
    }

    BN_free(k_inv);

    /* Сохраняем r и s */
    if (!save_signature(sigfile, r, s))
    {
        fprintf(stderr, "Failed to save signature\n");
        goto err;
    }

    printf("Signature saved to %s\n", sigfile);
    BN_free(p);
    BN_free(g);
    BN_free(x);
    BN_free(y);
    BN_free(H);
    BN_free(pm1);
    BN_free(k);
    BN_free(r);
    BN_free(s);
    BN_free(tmp);
    BN_free(gcd);
    BN_free(p_minus_1);
    BN_free(p_minus_2);
    BN_CTX_free(ctx);
    return 1;

err:
    if (p)
        BN_free(p);
    if (g)
        BN_free(g);
    if (x)
        BN_free(x);
    if (y)
        BN_free(y);
    if (H)
        BN_free(H);
    if (pm1)
        BN_free(pm1);
    if (k)
        BN_free(k);
    if (r)
        BN_free(r);
    if (s)
        BN_free(s);
    if (tmp)
        BN_free(tmp);
    BN_free(gcd);
    BN_free(p_minus_1);
    BN_free(p_minus_2);
    BN_CTX_free(ctx);
    return 0;
}

/* Проверка: g^H mod p ?= y^r * r^s mod p */
static int verify_file(const char *keyfile, const char *infile, const char *sigfile)
{
    BIGNUM *p = NULL, *g = NULL, *x = NULL, *y = NULL;
    if (!load_keyfile(keyfile, &p, &g, &x, &y)){
        fprintf(stderr, "Failed to load keyfile\n");
        return 0;
    }

    if (!y)
    {
        fprintf(stderr, "Public key y missing\n");
        return 0;
    }

    BIGNUM *r = NULL, *s = NULL;
    if (!load_signature(sigfile, &r, &s))
    {
        fprintf(stderr, "Failed to load signature\n");
        return 0;
    }

    /* хеш файла */
    unsigned char hash[32];
    if (!hash_file_sha256(infile, hash))
    {
        fprintf(stderr, "Failed to hash file\n");
        return 0;
    }
    BIGNUM *H = BN_bin2bn(hash, 32, NULL);
    if (!H)
    {
        fprintf(stderr, "BN_bin2bn failed\n");
        return 0;
    }

    BN_CTX *ctx = BN_CTX_new();
    if (!ctx)
    {
        fprintf(stderr, "BN_CTX_new failed\n");
        return 0;
    }

    /* Проверки на диапазон r и s:
       1 <= r <= p-1 (в нашем случае r != 0 mod p)
       0 <= s <= p-2  (s взят по модулю p-1) — обычно проверяется s in [0, p-2] или [1,p-2] */
    if (BN_is_zero(r) || BN_cmp(r, p) >= 0)
    {
        fprintf(stderr, "r out of range\n");
        goto fail;
    }
    /* s в диапазоне 0..p-2 (проверяем s < p-1) */
    BIGNUM *p_minus_1 = BN_new();
    if (!p_minus_1)
        goto fail;
    if (!BN_copy(p_minus_1, p))
        goto fail;
    if (!BN_sub_word(p_minus_1, 1))
        goto fail;
    if (BN_cmp(s, p_minus_1) >= 0)
    {
        fprintf(stderr, "s out of range\n");
        BN_free(p_minus_1);
        goto fail;
    }

    /* lhs = g^H mod p */
    BIGNUM *lhs = BN_new();
    BIGNUM *rhs = BN_new();
    BIGNUM *tmp = BN_new();
    if (!lhs || !rhs || !tmp)
        goto fail;
    if (!BN_mod_exp(lhs, g, H, p, ctx))
    {
        fprintf(stderr, "BN_mod_exp lhs failed\n");
        goto fail;
    }

    /* rhs = y^r * r^s mod p */
    if (!BN_mod_exp(rhs, y, r, p, ctx))
    {
        fprintf(stderr, "BN_mod_exp y^r failed\n");
        goto fail;
    }
    if (!BN_mod_exp(tmp, r, s, p, ctx))
    {
        fprintf(stderr, "BN_mod_exp r^s failed\n");
        goto fail;
    }
    if (!BN_mod_mul(rhs, rhs, tmp, p, ctx))
    {
        fprintf(stderr, "BN_mod_mul rhs failed\n");
        goto fail;
    }

    if (BN_cmp(lhs, rhs) == 0)
    {
        printf("Signature OK\n");
        BN_free(p);
        BN_free(g);
        if (x)
            BN_free(x);
        BN_free(y);
        BN_free(r);
        BN_free(s);
        BN_free(H);
        BN_free(p_minus_1);
        BN_free(lhs);
        BN_free(rhs);
        BN_free(tmp);
        BN_CTX_free(ctx);
        return 1;
    }
    else
    {
        printf("Signature FAIL\n");
    }

fail:
    if (p)
        BN_free(p);
    if (g)
        BN_free(g);
    if (x)
        BN_free(x);
    if (y)
        BN_free(y);
    if (r)
        BN_free(r);
    if (s)
        BN_free(s);
    if (H)
        BN_free(H);
    BN_CTX_free(ctx);
    return 0;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s genkey <bits> <keyfile>\n"
            "  %s sign <keyfile> <infile> <sigfile>\n"
            "  %s verify <keyfile> <infile> <sigfile>\n",
            prog, prog, prog);
}

int main(int argc, char **argv)
{
    if (argc < 2){
        usage(argv[0]);
        return 1;
    }
    OpenSSL_add_all_algorithms();
    RAND_poll();

    if (strcmp(argv[1], "genkey") == 0){
        if (argc != 4)
        {
            usage(argv[0]);
            return 1;
        }
        int bits = atoi(argv[2]);
        if (bits < 256)
        {
            fprintf(stderr, "bits should be >= 256\n");
            return 1;
        }
        if (!genkey(bits, argv[3]))
            return 1;
        return 0;
    }else if (strcmp(argv[1], "sign") == 0){
        if (argc != 5)
        {
            usage(argv[0]);
            return 1;
        }
        if (!sign_file(argv[2], argv[3], argv[4]))
            return 1;
        return 0;
    }else if (strcmp(argv[1], "verify") == 0){
        if (argc != 5){
            usage(argv[0]);
            return 1;
        }
        if (!verify_file(argv[2], argv[3], argv[4]))
            return 1;
        return 0;
    }else{
        usage(argv[0]);
        return 1;
    }
}

//     gcc -o 1 1.c -lcrypto
//  Примеры:
//     ./1 genkey 1024 keyfile.txt
//     ./1 sign keyfile.txt data.bin sig.txt
//     ./1 verify keyfile.txt data.bin sig.txt 