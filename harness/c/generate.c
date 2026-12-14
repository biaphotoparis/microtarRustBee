/* The generator of cases: « generate <leaf> <count> [cases] », the seed (hexadecimal) on its input; writes /cases/cases
   (the judge's framing: « <u32 length><bytes> »…). For each leaf:
   - FIXED cases, at every draw: the constants the original works with and their neighbours (the multiples of a
     step and the unsigned bounds around them, every error code and the ones beside them, the largest numbers a
     field holds and the least that it does not, a name of 0, 1, 99 and 100 bytes);
   - DRAWN cases: numbers of every size, headers whole and valid (their checksum right), then spoiled in the places
     the original reads (a checksum off by one, a null record, a field that is not octal, spaces and signs before a
     number, numbers longer than an unsigned holds, a field that runs into the next, a name with no zero byte, a type
     byte above 127), and cases of a wrong length, which a leaf refuses.
   The order is drawn too. A wrong leaf that is accepted names a path these cases do not reach: add the case here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST = 512, HEADER = 220, BLOCK = 512 };

static unsigned long long state[2];

static unsigned long long next(void)
{
    unsigned long long a = state[0], b = state[1];
    state[0] = b;
    a ^= a << 23;
    state[1] = a ^ b ^ (a >> 17) ^ (b >> 26);
    return state[1] + b;
}

static size_t below(size_t n) { return (size_t)(next() % n); }

typedef struct { unsigned char bytes[LONGEST]; size_t length; } text;

static void put(text *t, int byte)
{
    if (t->length < LONGEST)
        t->bytes[t->length++] = (unsigned char)byte;
}

static void put32(text *t, unsigned long v)
{
    int i;
    for (i = 0; i < 4; i++)
        put(t, (int)((v >> (8 * i)) & 255));
}

/* a number of any size: the bounds, a power of two and its neighbours, a small number, any bits */
static unsigned long number(void)
{
    switch (below(8)) {
    case 0: return below(4);
    case 1: return below(2048);
    case 2: return (unsigned long)(1ULL << below(32)) + (unsigned long)below(3) - 1;
    case 3: return 0xffffffffUL - below(4);
    case 4: return (unsigned long)below(1 << 24);
    case 5: return (unsigned long)(next() & 0xffffffffULL);
    case 6: return 07777777UL - below(3) + below(5);
    default: return (unsigned long)(next() & 0xffffffffULL) >> below(32);
    }
}

/* ---- round_up ---- */
static void round_up_case(text *t)
{
    static const unsigned long steps[] = {1, 2, 3, 8, 16, 100, 512, 1024, 4096, 65536, 0x80000000UL, 0xffffffffUL};
    put32(t, number());
    put32(t, below(6) ? steps[below(sizeof steps / sizeof *steps)] : number());
}

/* ---- the raw header (512 bytes), built as the original does ---- */
static void raw_checksum_of(const unsigned char *raw, unsigned long *sum)
{
    unsigned long res = 256;
    size_t i;
    for (i = 0; i < 148; i++)
        res += raw[i];
    for (i = 156; i < BLOCK; i++)
        res += raw[i];
    *sum = res;
}

static void raw_header(unsigned char *raw)
{
    unsigned long sum;
    char field[16];
    size_t i, name = below(4) ? below(100) : (size_t)(below(2) ? 99 : 0);
    memset(raw, 0, BLOCK);
    for (i = 0; i < name; i++)
        raw[i] = (unsigned char)(below(3) ? 'a' + below(26) : 32 + below(95));
    snprintf(field, sizeof field, "%lo", below(3) ? 0644UL + below(8) : number() & 07777777UL);
    memcpy(raw + 100, field, strlen(field) + 1);
    snprintf(field, sizeof field, "%lo", below(2) ? 1000UL : number() & 07777777UL);
    memcpy(raw + 108, field, strlen(field) + 1);
    snprintf(field, sizeof field, "%lo", number() & 07777777UL);
    memcpy(raw + 116, field, strlen(field) + 1);
    snprintf(field, sizeof field, "%lo", below(3) ? below(100000) : number());
    memcpy(raw + 124, field, strlen(field) + 1);
    snprintf(field, sizeof field, "%lo", below(2) ? 1500000000UL + below(100000000) : number());
    memcpy(raw + 136, field, strlen(field) + 1);
    raw[156] = (unsigned char)(below(4) ? (size_t)"0123456"[below(7)] : below(256));
    name = below(3) ? 0 : below(100);
    for (i = 0; i < name; i++)
        raw[157 + i] = (unsigned char)('a' + below(26));
    raw_checksum_of(raw, &sum);
    snprintf(field, sizeof field, "%06lo", sum);
    memcpy(raw + 148, field, 6);
    raw[155] = ' ';
}

/* ---- checksum ---- */
static void checksum_case(text *t)
{
    unsigned char raw[BLOCK];
    size_t i;
    switch (below(5)) {
    case 0: for (i = 0; i < BLOCK; i++) raw[i] = (unsigned char)next(); break;
    case 1: memset(raw, (int)below(256), BLOCK); break;
    case 2: raw_header(raw); break;
    case 3: raw_header(raw); raw[below(BLOCK)] = (unsigned char)next(); break;
    default: memset(raw, 0, BLOCK); raw[below(BLOCK)] = (unsigned char)next(); break;
    }
    if (below(40) == 0) {
        for (i = 0; i < 1 + below(BLOCK - 1); i++) put(t, raw[i]); /* a wrong length, refused */
        return;
    }
    for (i = 0; i < BLOCK; i++)
        put(t, raw[i]);
}

/* ---- strerror ---- */
static void strerror_case(text *t)
{
    unsigned long code;
    switch (below(8)) {
    case 0: code = (unsigned long)(-(long)below(10)) & 0xffffffffUL; break;
    case 1: code = below(3); break;
    case 2: code = (unsigned long)(-(long)(8 + below(4))) & 0xffffffffUL; break;
    case 3: code = (unsigned long)(next() & 0xffffffffULL); break;
    default: code = (unsigned long)(next() & 0xffffffffULL) >> below(32); break;
    }
    if (below(30) == 0) {
        put(t, (int)below(256)); /* a wrong length */
        return;
    }
    put32(t, code);
}

/* ---- header_to_raw ---- */
static void header_to_raw_case(text *t)
{
    size_t i, name = below(4) ? below(100) : (size_t)(below(3) ? 99 : 100), link = below(3) ? 0 : below(100);
    unsigned long mode = below(5) ? (below(2) ? 0644UL : number() & 07777777UL) : number();
    unsigned long owner = below(5) ? (below(2) ? 1000UL : number() & 07777777UL) : number();
    put32(t, mode);
    put32(t, owner);
    put32(t, number());
    put32(t, number());
    put32(t, below(3) == 0 ? 0 : below(3) == 0 ? number() : (unsigned long)"0123456"[below(7)]);
    for (i = 0; i < 100; i++)
        put(t, i < name ? 1 + (int)below(255) : 0);
    for (i = 0; i < 100; i++)
        put(t, i < link ? 1 + (int)below(255) : 0);
    if (below(30) == 0)
        t->length -= 1 + below(HEADER - 1); /* a wrong length */
}

/* ---- raw_to_header ---- */
static void spoil_number(unsigned char *raw, size_t at, size_t room)
{
    static const char *forms[] = {"", " 17", "\t\n 7", "+12", "-1", "-0", "0", "00000000017", "7777777777777", "37777777777",
        "40000000000", "77777777777777777777777", "1777777777777777777777", "2000000000000000000000", "1777777777777777777778",
        "8", "9", "7 7", "12abc", "x", "  ", "0x1f", "1_0", "0.5", "7\0" "1"};
    const char *form = forms[below(sizeof forms / sizeof *forms)];
    size_t length = strlen(form), i;
    if (form[0] == '7' && form[1] == '\0' && below(2))
        length = 3; /* a number with a zero byte inside: the scan stops there */
    if (length > room)
        length = room;
    for (i = 0; i < room; i++)
        raw[at + i] = i < length ? (unsigned char)form[i] : (below(5) ? 0 : (unsigned char)(below(2) ? '7' : ' '));
}

static void fix_checksum(unsigned char *raw)
{
    unsigned long sum;
    char field[16];
    raw_checksum_of(raw, &sum);
    snprintf(field, sizeof field, "%06lo", sum);
    memcpy(raw + 148, field, 7);
    raw[155] = ' ';
}

static void raw_to_header_case(text *t)
{
    unsigned char raw[BLOCK];
    size_t i;
    raw_header(raw);
    switch (below(14)) {
    case 0: break;
    case 1: break;
    case 2: raw[148] = 0; break;                                                  /* a null record */
    case 3: memset(raw, 0, BLOCK); break;
    case 4: raw[148 + below(6)] ^= (unsigned char)(1 + below(3)); break;          /* off by a little */
    case 5: { size_t at = below(5) < 2 ? 100 : below(2) ? 108 : below(2) ? 116 : below(2) ? 124 : 136;
              size_t room = at == 100 || at == 108 || at == 116 ? 8 : 12;
              spoil_number(raw, at, room); fix_checksum(raw); break; }
    case 6: spoil_number(raw, 148, 8); break;                                      /* the checksum field itself */
    case 7: { size_t at = below(2) ? 148 : 136; unsigned long long digits = 0; spoil_number(raw, at, 8);
              (void)digits; fix_checksum(raw); break; }
    case 8: for (i = 0; i < 100; i++) raw[i] = (unsigned char)('a' + below(26)); fix_checksum(raw); break;  /* a name with no zero byte */
    case 9: for (i = 0; i < 100; i++) raw[157 + i] = (unsigned char)('a' + below(26)); fix_checksum(raw); break;
    case 10: raw[156] = (unsigned char)(128 + below(128)); fix_checksum(raw); break;                       /* a type above 127 */
    case 11: for (i = 100; i < 156; i++) raw[i] = (unsigned char)(below(2) ? '7' : '0' + below(8)); fix_checksum(raw); break; /* the fields run into each other */
    case 12: raw[below(BLOCK)] = (unsigned char)next(); break;
    default: for (i = 0; i < 1 + below(30); i++) raw[100 + below(112)] = (unsigned char)(below(3) ? '0' + below(8) : next()); fix_checksum(raw); break;
    }
    if (below(40) == 0) {
        for (i = 0; i < 1 + below(BLOCK - 1); i++) put(t, raw[i]); /* a wrong length, refused */
        return;
    }
    for (i = 0; i < BLOCK; i++)
        put(t, raw[i]);
}

/* fixed cases */
static void fixed_case(text *t, const char *leaf, size_t i)
{
    if (!strcmp(leaf, "round_up")) {
        static const unsigned long pairs[][2] = {{0, 1}, {0, 512}, {1, 512}, {511, 512}, {512, 512}, {513, 512}, {0xffffffffUL, 512},
            {0xfffffe00UL, 512}, {0xfffffe01UL, 512}, {5, 0}, {0, 0}, {7, 1}, {1, 0xffffffffUL}, {0xffffffffUL, 0xffffffffUL},
            {0xffffffffUL, 2}, {0x80000000UL, 0x80000000UL}, {0x80000001UL, 0x80000000UL}, {100, 3}};
        put32(t, pairs[i][0]);
        put32(t, pairs[i][1]);
    } else if (!strcmp(leaf, "strerror")) {
        put32(t, (unsigned long)(-(long)i + 3) & 0xffffffffUL); /* 3, 2, 1, 0, -1 … -11 */
    } else if (!strcmp(leaf, "checksum")) {
        unsigned char raw[BLOCK];
        size_t k;
        memset(raw, i == 1 ? 255 : 0, BLOCK);
        if (i == 2) { memset(raw + 148, ' ', 8); }
        for (k = 0; k < (i == 3 ? 0 : BLOCK); k++)
            put(t, raw[k]);
    } else if (!strcmp(leaf, "header_to_raw")) {
        size_t k;
        unsigned long mode = i == 1 ? 07777777UL : i == 2 ? 010000000UL : 0, owner = i == 3 ? 07777777UL : i == 4 ? 010000000UL : 0;
        size_t name = i == 5 ? 1 : i == 6 ? 99 : i == 7 ? 100 : 0;
        put32(t, mode);
        put32(t, owner);
        put32(t, i == 8 ? 0xffffffffUL : 0);
        put32(t, i == 9 ? 0xffffffffUL : 0);
        put32(t, i == 10 ? 256 : i == 11 ? '5' : i == 12 ? 0xff : 0);
        for (k = 0; k < 100; k++) put(t, k < name ? 'n' : 0);
        for (k = 0; k < 100; k++) put(t, i == 13 ? 'l' : 0);
    } else {
        unsigned char raw[BLOCK];
        size_t k;
        raw_header(raw);
        if (i == 0) memset(raw, 0, BLOCK);
        if (i == 1) { raw[148] = 0; }
        for (k = 0; k < BLOCK; k++) put(t, raw[k]);
    }
}

int main(int argc, char **argv)
{
    char seed[72] = {0};
    void (*draw)(text *) = NULL;
    size_t known = 0, count, i, bound;
    text *cases;
    FILE *out;
    if (argc < 3 || argc > 4 || (count = strtoul(argv[2], NULL, 10)) < 1)
        return 2;
    /* (each leaf's bound is its unit's « case_bytes » in bee/reference/project.json: no case is ever longer) */
    if (!strcmp(argv[1], "round_up")) draw = round_up_case, known = 18, bound = 8;
    else if (!strcmp(argv[1], "checksum")) draw = checksum_case, known = 4, bound = 512;
    else if (!strcmp(argv[1], "strerror")) draw = strerror_case, known = 15, bound = 4;
    else if (!strcmp(argv[1], "header_to_raw")) draw = header_to_raw_case, known = 14, bound = 220;
    else if (!strcmp(argv[1], "raw_to_header")) draw = raw_to_header_case, known = 2, bound = 512;
    else return 2;
    if (!fgets(seed, sizeof seed, stdin) || strlen(seed) < 32)
        return 2;
    for (i = 0; i < 32; i++)
        state[i / 16] = state[i / 16] * 16 + (unsigned long long)(seed[i] <= '9' ? seed[i] - '0' : (seed[i] | 32) - 'a' + 10);
    state[0] |= 1;
    cases = calloc(count, sizeof *cases);
    if (!cases)
        return 3;
    for (i = 0; i < count; i++) {
        if (i < known)
            fixed_case(&cases[i], argv[1], i);
        else
            draw(&cases[i]);
        if (cases[i].length > bound)
            cases[i].length = bound;                                 /* (a case cut at the bound is a case too) */
    }
    for (i = count - 1; i > 0; i--) {
        size_t other = below(i + 1);
        text kept = cases[i];
        cases[i] = cases[other];
        cases[other] = kept;
    }
    out = fopen(argc > 3 ? argv[3] : "/cases/cases", "wb");
    if (!out)
        return 3;
    for (i = 0; i < count; i++) {
        unsigned char b[4];
        b[0] = (unsigned char)cases[i].length, b[1] = (unsigned char)(cases[i].length >> 8), b[2] = 0, b[3] = 0;
        fwrite(b, 1, 4, out);
        fwrite(cases[i].bytes, 1, cases[i].length, out);
    }
    free(cases);
    return fclose(out) == 0 ? 0 : 3;
}
