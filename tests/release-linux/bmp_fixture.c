/* Bounded 24-bit BMP writer and one-pixel flip for the comparator controls. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BMP_FILE_LIMIT (16ul * 1024ul * 1024ul)
#define BMP_DIM_LIMIT 16384u
#define BMP_HEADER 54u

struct image {
    uint8_t *data;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
};

static int fail(const char *message)
{
    fprintf(stderr, "bmp_fixture: %s\n", message);
    return 2;
}

static void put16(uint8_t *b, size_t off, uint32_t v)
{
    b[off] = (uint8_t)(v & 0xFFu);
    b[off + 1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put32(uint8_t *b, size_t off, uint32_t v)
{
    b[off] = (uint8_t)(v & 0xFFu);
    b[off + 1] = (uint8_t)((v >> 8) & 0xFFu);
    b[off + 2] = (uint8_t)((v >> 16) & 0xFFu);
    b[off + 3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t get16(const uint8_t *b, size_t off)
{
    return (uint32_t)b[off] | (uint32_t)b[off + 1] << 8;
}

static uint32_t get32(const uint8_t *b, size_t off)
{
    return (uint32_t)b[off] | (uint32_t)b[off + 1] << 8 | (uint32_t)b[off + 2] << 16 |
           (uint32_t)b[off + 3] << 24;
}

static int parse_dim(const char *text, unsigned long *out)
{
    unsigned long v = 0;
    if (*text == '\0')
        return 1;
    for (const char *p = text; *p != '\0'; p++) {
        if (*p < '0' || *p > '9')
            return 1;
        v = v * 10u + (unsigned long)(*p - '0');
        if (v > BMP_DIM_LIMIT)
            return 1;
    }
    if (v == 0)
        return 1;
    *out = v;
    return 0;
}

static int parse_coord(const char *text, unsigned long limit, unsigned long *out)
{
    unsigned long v = 0;
    if (*text == '\0')
        return 1;
    for (const char *p = text; *p != '\0'; p++) {
        if (*p < '0' || *p > '9')
            return 1;
        v = v * 10u + (unsigned long)(*p - '0');
        if (v >= limit)
            return 1;
    }
    *out = v;
    return 0;
}

static int parse_colour(const char *text, unsigned *out)
{
    unsigned v = 0;
    if (strlen(text) != 6)
        return 1;
    for (const char *p = text; *p != '\0'; p++) {
        unsigned digit;
        if (*p >= '0' && *p <= '9')
            digit = (unsigned)(*p - '0');
        else if (*p >= 'a' && *p <= 'f')
            digit = (unsigned)(*p - 'a') + 10u;
        else if (*p >= 'A' && *p <= 'F')
            digit = (unsigned)(*p - 'A') + 10u;
        else
            return 1;
        v = (v << 4) | digit;
    }
    *out = v;
    return 0;
}

static int write_file(const char *path, const uint8_t *buf, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL)
        return fail("cannot open output");
    int rc = fwrite(buf, 1, n, f) == n ? 0 : 1;
    if (fclose(f) != 0)
        rc = 1;
    return rc == 0 ? 0 : fail("cannot write output");
}

static void init_image(uint8_t *b, unsigned long width, unsigned long height, uint64_t stride,
                       uint64_t size)
{
    b[0] = 'B';
    b[1] = 'M';
    put32(b, 2, (uint32_t)size);
    put32(b, 10, BMP_HEADER);
    put32(b, 14, 40u);
    put32(b, 18, (uint32_t)width);
    put32(b, 22, (uint32_t)height);
    put16(b, 26, 1u);
    put16(b, 28, 24u);
    put32(b, 34, (uint32_t)(stride * height));
}

static uint8_t *alloc_image(unsigned long width, unsigned long height, uint64_t *stride,
                            uint64_t *size)
{
    *stride = ((uint64_t)width * 24u + 31u) / 32u * 4u;
    *size = BMP_HEADER + *stride * height;
    if (*size > BMP_FILE_LIMIT)
        return NULL;
    uint8_t *b = calloc((size_t)*size, 1u);
    if (b != NULL)
        init_image(b, width, height, *stride, *size);
    return b;
}

static int do_write(const char *out, const char *ws, const char *hs, const char *colour)
{
    unsigned long width, height;
    unsigned rgb;
    if (parse_dim(ws, &width) != 0 || parse_dim(hs, &height) != 0)
        return fail("width and height must be 1..16384");
    if (parse_colour(colour, &rgb) != 0)
        return fail("colour must be six hex digits");
    uint64_t stride, size;
    uint8_t *b = alloc_image(width, height, &stride, &size);
    if (b == NULL)
        return fail("image exceeds the 16 MiB bound or memory ran out");
    uint8_t r = (uint8_t)((rgb >> 16) & 0xFFu);
    uint8_t g = (uint8_t)((rgb >> 8) & 0xFFu);
    uint8_t bl = (uint8_t)(rgb & 0xFFu);
    for (unsigned long y = 0; y < height; y++) {
        uint8_t *row = b + BMP_HEADER + stride * y;
        for (unsigned long x = 0; x < width; x++) {
            row[x * 3u] = bl;
            row[x * 3u + 1u] = g;
            row[x * 3u + 2u] = r;
        }
    }
    int rc = write_file(out, b, (size_t)size);
    free(b);
    return rc;
}

/* A deterministic, detailed frame: every pixel differs from its neighbours and
 * none is black, so a uniform image differs at the first pixel. */
static int do_pattern(const char *out, const char *ws, const char *hs)
{
    unsigned long width, height;
    if (parse_dim(ws, &width) != 0 || parse_dim(hs, &height) != 0)
        return fail("width and height must be 1..16384");
    uint64_t stride, size;
    uint8_t *b = alloc_image(width, height, &stride, &size);
    if (b == NULL)
        return fail("image exceeds the 16 MiB bound or memory ran out");
    for (unsigned long y = 0; y < height; y++) {
        uint8_t *row = b + BMP_HEADER + stride * y;
        for (unsigned long x = 0; x < width; x++) {
            row[x * 3u] = (uint8_t)((x * 5u + y * 17u + 0x60u) & 0xFFu);
            row[x * 3u + 1u] = (uint8_t)((x * 13u + y * 3u + 0x20u) & 0xFFu);
            row[x * 3u + 2u] = (uint8_t)((x * 7u + y * 11u + 0x40u) & 0xFFu);
        }
    }
    int rc = write_file(out, b, (size_t)size);
    free(b);
    return rc;
}

static int bad(uint8_t *b, const char *message)
{
    free(b);
    return fail(message);
}

static int read_bmp(const char *path, struct image *img)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return fail("cannot open input");
    long end = -1;
    if (fseek(f, 0, SEEK_END) == 0)
        end = ftell(f);
    if (end <= 0 || (unsigned long)end > BMP_FILE_LIMIT || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return fail("input is empty or exceeds the 16 MiB bound");
    }
    size_t n = (size_t)end;
    uint8_t *b = malloc(n);
    if (b == NULL) {
        fclose(f);
        return fail("out of memory");
    }
    if (fread(b, 1, n, f) != n) {
        free(b);
        fclose(f);
        return fail("cannot read input");
    }
    fclose(f);
    if (n < BMP_HEADER || b[0] != 'B' || b[1] != 'M')
        return bad(b, "input is not a BMP");
    uint32_t offset = get32(b, 10);
    uint32_t header = get32(b, 14);
    uint32_t width = get32(b, 18);
    uint32_t height = get32(b, 22);
    uint32_t planes = get16(b, 26);
    uint32_t bpp = get16(b, 28);
    uint32_t comp = get32(b, 30);
    uint32_t declared = get32(b, 2);
    if (header != 40u || planes != 1u || bpp != 24u || comp != 0u)
        return bad(b, "input must be an uncompressed 24-bit BMP");
    if (offset != BMP_HEADER)
        return bad(b, "input data offset must be 54");
    if (width == 0u || width > BMP_DIM_LIMIT || height == 0u || height > BMP_DIM_LIMIT)
        return bad(b, "input dimensions are out of bounds");
    uint64_t stride = ((uint64_t)width * 24u + 31u) / 32u * 4u;
    uint64_t expected = BMP_HEADER + stride * height;
    if (declared != expected || expected != n)
        return bad(b, "input size does not match its header");
    img->data = b;
    img->width = width;
    img->height = height;
    img->stride = (uint32_t)stride;
    return 0;
}

static int do_flip(const char *in, const char *out, const char *xs, const char *ys)
{
    struct image img;
    if (read_bmp(in, &img) != 0)
        return 2;
    unsigned long x, y;
    if (parse_coord(xs, img.width, &x) != 0 || parse_coord(ys, img.height, &y) != 0) {
        free(img.data);
        return fail("pixel coordinate is outside the image");
    }
    /* BMP rows are stored bottom-up; the coordinate is top-down. */
    uint64_t row = (uint64_t)(img.height - 1u - y);
    uint8_t *p = img.data + BMP_HEADER + row * img.stride + (size_t)x * 3u;
    p[0] = (uint8_t)(255u - p[0]);
    p[1] = (uint8_t)(255u - p[1]);
    p[2] = (uint8_t)(255u - p[2]);
    int rc = write_file(out, img.data, (size_t)(BMP_HEADER + (uint64_t)img.stride * img.height));
    free(img.data);
    return rc;
}

int main(int argc, char **argv)
{
    if (argc == 6 && strcmp(argv[1], "write") == 0)
        return do_write(argv[2], argv[3], argv[4], argv[5]);
    if (argc == 5 && strcmp(argv[1], "pattern") == 0)
        return do_pattern(argv[2], argv[3], argv[4]);
    if (argc == 6 && strcmp(argv[1], "flip") == 0)
        return do_flip(argv[2], argv[3], argv[4], argv[5]);
    fprintf(stderr, "usage: bmp_fixture write OUT WIDTH HEIGHT RRGGBB\n"
                    "       bmp_fixture pattern OUT WIDTH HEIGHT\n"
                    "       bmp_fixture flip IN OUT X Y\n");
    return 2;
}
