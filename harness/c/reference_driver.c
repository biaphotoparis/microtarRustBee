/* The reference's driver: « reference <leaf> [cases [answers]] » reads a file of cases (/cases/cases) and writes a
   file of answers (/answers/answers), one answer per case.
   It holds the ORIGINAL whole (reference/microtar.c is included as it is, so that its static functions are reached
   here) and says, leaf by leaf, what the input is and what the answer is: port/LEAVES.md says the same in words.
   Each leaf is made a total function: where the original may not be called (it would divide by zero, write past a
   field or read an unset number), the driver refuses and does not call it.

   Framing (the judge's): cases « <u32 length><bytes> »…, answers « <u32 index><u8 status><u32 length><bytes> »…,
   little-endian; status 0 with the answer, or 1, a refusal, with nothing. */
#include "../../reference/microtar.c"

typedef int (*leaf_function)(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len);

static unsigned long u32_at(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned long)p[3] << 24); }

static void put_le(unsigned char *p, unsigned long v, int bytes)
{
    int i;
    for (i = 0; i < bytes; i++)
        p[i] = (unsigned char)(v >> (8 * i));
}

/* a field of the header, « bytes » long, holds a zero byte */
static int ended(const unsigned char *p, size_t bytes) { return memchr(p, 0, bytes) != NULL; }

static int leaf_round_up(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    unsigned value, step;
    if (n != 8 || cap < 4)
        return 1;
    value = (unsigned)u32_at(in);
    step = (unsigned)u32_at(in + 4);
    if (step == 0)
        return 1; /* the original divides by it */
    put_le(out, round_up(value, step), 4);
    *len = 4;
    return 0;
}

static int leaf_checksum(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    if (n != sizeof(mtar_raw_header_t) || cap < 4)
        return 1;
    put_le(out, checksum((const mtar_raw_header_t *)in), 4);
    *len = 4;
    return 0;
}

static int leaf_strerror(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    const char *text;
    if (n != 4)
        return 1;
    text = mtar_strerror((int)(unsigned)u32_at(in));
    *len = strlen(text);
    if (*len > cap)
        return 1;
    memcpy(out, text, *len);
    return 0;
}

enum { HEADER_BYTES = 20 + 100 + 100 };

static int leaf_header_to_raw(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    mtar_header_t h;
    mtar_raw_header_t rh;
    if (n != HEADER_BYTES || cap < sizeof rh)
        return 1;
    if (!ended(in + 20, 100) || !ended(in + 120, 100))
        return 1; /* the original copies a name up to its zero byte */
    if (u32_at(in) > 07777777 || u32_at(in + 4) > 07777777)
        return 1; /* the original writes the number in a field of eight bytes, its zero included */
    memset(&h, 0, sizeof h);
    h.mode = (unsigned)u32_at(in);
    h.owner = (unsigned)u32_at(in + 4);
    h.size = (unsigned)u32_at(in + 8);
    h.mtime = (unsigned)u32_at(in + 12);
    h.type = (unsigned)u32_at(in + 16);
    memcpy(h.name, in + 20, 100);
    memcpy(h.linkname, in + 120, 100);
    memset(&rh, 0xA5, sizeof rh); /* the original clears it whole */
    if (header_to_raw(&rh, &h) != MTAR_ESUCCESS)
        return 1;
    memcpy(out, &rh, sizeof rh);
    *len = sizeof rh;
    return 0;
}

static int leaf_raw_to_header(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    mtar_header_t h;
    mtar_raw_header_t *rh;
    unsigned scanned = 0;
    int err;
    if (n != sizeof(mtar_raw_header_t) || cap < 4 + HEADER_BYTES)
        return 1;
    /* The original scans numbers with « %o » on fields that need not end in a zero byte: it goes on into the
       fields that follow. It is given the 512 bytes and one zero byte after them, which stops it there. */
    rh = malloc(n + 1);
    if (!rh)
        exit(3);
    memcpy(rh, in, n);
    ((unsigned char *)rh)[n] = 0;
    memset(&h, 0, sizeof h);
    if (*rh->checksum != '\0') {
        if (sscanf(rh->checksum, "%o", &scanned) != 1) {
            free(rh);
            return 1; /* the original would compare with a number it never set */
        }
        if (scanned == checksum(rh) && (!ended((const unsigned char *)rh->name, 100) || !ended((const unsigned char *)rh->linkname, 100))) {
            free(rh);
            return 1; /* the original copies a name up to its zero byte */
        }
    }
    err = raw_to_header(&h, rh);
    free(rh);
    put_le(out, (unsigned long)(unsigned)err, 4);
    *len = 4;
    if (err == MTAR_ESUCCESS) {
        put_le(out + 4, h.mode, 4);
        put_le(out + 8, h.owner, 4);
        put_le(out + 12, h.size, 4);
        put_le(out + 16, h.mtime, 4);
        put_le(out + 20, h.type, 4);
        memcpy(out + 24, h.name, 100);
        memcpy(out + 124, h.linkname, 100);
        *len = 4 + HEADER_BYTES;
    }
    return 0;
}

static void put_u32(FILE *f, unsigned long v)
{
    unsigned char b[4];
    put_le(b, v, 4);
    fwrite(b, 1, 4, f);
}

int main(int argc, char **argv)
{
    static const struct { const char *name; leaf_function leaf; } leaves[] = {
        {"round_up", leaf_round_up}, {"checksum", leaf_checksum}, {"strerror", leaf_strerror},
        {"header_to_raw", leaf_header_to_raw}, {"raw_to_header", leaf_raw_to_header}};
    leaf_function leaf = NULL;
    FILE *in, *out;
    unsigned char *cases;
    long size;
    size_t at = 0, i;
    unsigned long index = 0;
    for (i = 0; argc >= 2 && argc <= 4 && i < sizeof leaves / sizeof *leaves; i++)
        if (!strcmp(argv[1], leaves[i].name))
            leaf = leaves[i].leaf;
    if (!leaf)
        return 2;
    in = fopen(argc > 2 ? argv[2] : "/cases/cases", "rb");
    if (!in || fseek(in, 0, SEEK_END) || (size = ftell(in)) < 0 || fseek(in, 0, SEEK_SET))
        return 3;
    cases = malloc((size_t)size + 1);
    if (!cases || fread(cases, 1, (size_t)size, in) != (size_t)size)
        return 3;
    fclose(in);
    out = fopen(argc > 3 ? argv[3] : "/answers/answers", "wb");
    if (!out)
        return 3;
    while (at + 4 <= (size_t)size) {
        unsigned long n = u32_at(cases + at);
        size_t cap = 6 * n + 16, len = 0;
        unsigned char *copy, *buffer;
        int status;
        at += 4;
        if (n > (size_t)size - at)
            return 3;
        /* the case in a block of its own, of exactly its length, so that a read beyond it is seen by the sanitizer */
        copy = malloc(n ? n : 1);
        buffer = calloc(cap, 1);
        if (!copy || !buffer)
            return 3;
        memcpy(copy, cases + at, n);
        status = leaf(copy, n, buffer, cap, &len);
        if (status == 0 && len > cap)
            return 4;
        put_u32(out, index++);
        fputc(status, out);
        put_u32(out, status == 0 ? len : 0);
        if (status == 0)
            fwrite(buffer, 1, len, out);
        free(copy);
        free(buffer);
        at += n;
    }
    free(cases);
    return (at == (size_t)size && fclose(out) == 0) ? 0 : 3;
}
