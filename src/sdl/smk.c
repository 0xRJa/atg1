/*
 * Smacker decoder for the startup movie.
 *
 * Written from the public format description:
 * https://wiki.multimedia.cx/index.php/Smacker
 * It is not derived from libsmacker, FFmpeg, ScummVM, or other Smacker source.
 */

#include "smk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct SmkNode {
    int32_t child[2];
    int32_t value;
    int32_t slot; /* -1 literal, otherwise a recent-value cache slot */
} SmkNode;

#define SMK_MAX_NODES     262144
#define SMK_MAX_FRAME_US  60000000u /* one minute; keeps pacing arithmetic finite */
#define SMK_MIN_FRAME_US  1000u     /* the old whole-millisecond floor */

typedef struct SmkTree {
    SmkNode* node;
    int32_t count;
    int32_t cap;
    int32_t limit; /* node budget; 0 = SMK_MAX_NODES */
    int32_t root;
    int32_t cache[3];
} SmkTree;

typedef struct SmkBig {
    SmkTree low;
    SmkTree high;
    SmkTree main;
} SmkBig;

typedef struct SmkBits {
    const uint8_t* p;
    uint32_t size;
    uint32_t index;
    uint32_t bit;
    int32_t over;
} SmkBits;

struct SmkFile {
    uint8_t* file;
    uint32_t file_size;

    uint32_t coded_w;
    uint32_t coded_h;
    uint32_t out_w;
    uint32_t out_h;
    uint32_t y_scale;
    uint32_t frames;
    uint32_t frame_i;
    uint64_t frame_us;
    int32_t is_v4;

    uint32_t cursor;
    uint32_t* frame_size;
    uint8_t* frame_type;
    uint8_t* frame_key;

    uint8_t* pixels;
    uint8_t palette[768];

    int32_t audio_ok;
    uint32_t audio_rate;
    uint32_t audio_channels;
    uint32_t audio_bits;
    int32_t audio_compressed;
    uint8_t* audio;
    uint32_t audio_cap;
    uint32_t audio_size;

    SmkBig mmap;
    SmkBig mclr;
    SmkBig full;
    SmkBig block_type;
};

static const uint8_t k_palmap[64] = {
    0x00, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C,
    0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38, 0x3C,
    0x41, 0x45, 0x49, 0x4D, 0x51, 0x55, 0x59, 0x5D,
    0x61, 0x65, 0x69, 0x6D, 0x71, 0x75, 0x79, 0x7D,
    0x82, 0x86, 0x8A, 0x8E, 0x92, 0x96, 0x9A, 0x9E,
    0xA2, 0xA6, 0xAA, 0xAE, 0xB2, 0xB6, 0xBA, 0xBE,
    0xC3, 0xC7, 0xCB, 0xCF, 0xD3, 0xD7, 0xDB, 0xDF,
    0xE3, 0xE7, 0xEB, 0xEF, 0xF3, 0xF7, 0xFB, 0xFF
};

static const uint32_t k_run[64] = {
    1, 2, 3, 4, 5, 6, 7, 8,
    9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24,
    25, 26, 27, 28, 29, 30, 31, 32,
    33, 34, 35, 36, 37, 38, 39, 40,
    41, 42, 43, 44, 45, 46, 47, 48,
    49, 50, 51, 52, 53, 54, 55, 56,
    57, 58, 59, 128, 256, 512, 1024, 2048
};

static uint32_t rd32(const uint8_t* p)
{
    return (uint32_t)p[0]
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);
}

static void bits_init(SmkBits* b, const uint8_t* p, uint32_t size)
{
    b->p = p;
    b->size = size;
    b->index = 0;
    b->bit = 0;
    b->over = 0;
}

static int32_t get_bit(SmkBits* b)
{
    int32_t bit;

    if (b->index >= b->size) {
        b->over = 1;
        return 0;
    }
    bit = (b->p[b->index] >> b->bit) & 1;
    b->bit++;
    if (b->bit == 8) {
        b->bit = 0;
        b->index++;
    }
    return bit;
}

static int32_t get_bits(SmkBits* b, int32_t n)
{
    int32_t value = 0;
    int32_t i;

    for (i = 0; i < n; i++)
        value |= get_bit(b) << i;
    return value;
}

static void tree_clear(SmkTree* tree)
{
    free(tree->node);
    tree->node = NULL;
    tree->count = 0;
    tree->cap = 0;
    tree->limit = 0;
    tree->root = -1;
    tree->cache[0] = 0;
    tree->cache[1] = 0;
    tree->cache[2] = 0;
}

static void big_clear(SmkBig* big)
{
    tree_clear(&big->low);
    tree_clear(&big->high);
    tree_clear(&big->main);
}

static int32_t add_node(SmkTree* tree)
{
    SmkNode* grown;
    int32_t cap;
    int32_t limit = (tree->limit > 0 && tree->limit < SMK_MAX_NODES) ? tree->limit : SMK_MAX_NODES;

    if (tree->count < 0 || tree->count >= limit)
        return -1;
    if (tree->count >= tree->cap) {
        cap = tree->cap ? tree->cap * 2 : 256;
        if (cap <= tree->count)
            return -1;
        grown = (SmkNode*)realloc(tree->node, (size_t)cap * sizeof(SmkNode));
        if (!grown)
            return -1;
        tree->node = grown;
        tree->cap = cap;
    }
    tree->node[tree->count].child[0] = -1;
    tree->node[tree->count].child[1] = -1;
    tree->node[tree->count].value = 0;
    tree->node[tree->count].slot = -1;
    return tree->count++;
}

static int32_t walk_tree(SmkBits* bits, SmkTree* tree)
{
    int32_t n;
    int32_t next;

    if (!tree->node || tree->root < 0)
        return -1;
    n = tree->root;
    while (tree->node[n].child[0] >= 0) {
        next = tree->node[n].child[get_bit(bits) ? 1 : 0];
        if (next < 0)
            return -1;
        n = next;
    }
    return n;
}

static int32_t decode_small(SmkBits* bits, SmkTree* tree)
{
    int32_t n;

    if (!tree || tree->root < 0)
        return 0;
    n = walk_tree(bits, tree);
    if (n < 0)
        return 0;
    return tree->node[n].value;
}

static int32_t decode_big(SmkBits* bits, SmkTree* tree)
{
    int32_t n;
    int32_t value;

    n = walk_tree(bits, tree);
    if (n < 0)
        return 0;
    if (tree->node[n].slot >= 0)
        value = tree->cache[tree->node[n].slot];
    else
        value = tree->node[n].value;
    if (tree->cache[0] != value) {
        tree->cache[2] = tree->cache[1];
        tree->cache[1] = tree->cache[0];
        tree->cache[0] = value;
    }
    return value;
}

static int32_t build_body(SmkBits* bits, SmkTree* tree, int32_t is16, SmkTree* low, SmkTree* high, const int32_t* markers)
{
    int32_t* stack = NULL;
    int32_t sp = 0;
    int32_t scap = 0;
    int32_t root;
    int32_t current;
    int32_t ok = 0;
    int32_t m;

    root = add_node(tree);
    if (root < 0)
        goto done;
    tree->root = root;
    current = root;

    for (;;) {
        if (get_bit(bits)) {
            int32_t left;
            int32_t ncap;
            int32_t* grown;

            if (sp == scap) {
                ncap = scap ? scap * 2 : 64;
                if (ncap > 65536)
                    goto done;
                grown = (int32_t*)realloc(stack, (size_t)ncap * sizeof(int32_t));
                if (!grown)
                    goto done;
                stack = grown;
                scap = ncap;
            }
            stack[sp++] = current;
            left = add_node(tree);
            if (left < 0)
                goto done;
            tree->node[current].child[0] = left;
            current = left;
        } else {
            int32_t value;
            int32_t parent;
            int32_t right;

            if (is16) {
                /* Separate statements: the low byte's code comes first in the stream. */
                value = decode_small(bits, low);
                value |= decode_small(bits, high) << 8;
                tree->node[current].slot = -1;
                for (m = 0; m < 3; m++) {
                    if (markers && value == markers[m]) {
                        tree->node[current].slot = m;
                        break;
                    }
                }
            } else {
                value = get_bits(bits, 8);
            }
            tree->node[current].value = value;
            tree->node[current].child[0] = -1;
            tree->node[current].child[1] = -1;
            if (sp == 0) {
                ok = 1;
                goto done;
            }
            parent = stack[--sp];
            right = add_node(tree);
            if (right < 0)
                goto done;
            tree->node[parent].child[1] = right;
            current = right;
        }
    }

done:
    free(stack);
    return ok;
}

/* An absent tree decodes to 0 without reading bits; only a present tree has the closing 0 bit. */
static int32_t build_small(SmkBits* bits, SmkTree* tree)
{
    tree->root = -1;
    if (!get_bit(bits)) {
        tree->root = add_node(tree);
        return tree->root >= 0;
    }
    if (!build_body(bits, tree, 0, NULL, NULL, NULL))
        return 0;
    get_bit(bits);
    return 1;
}

static int32_t build_codec(SmkBits* bits, SmkBig* big, uint32_t alloc_size)
{
    int32_t i;
    uint32_t limit;

    big_clear(big);
    if (!get_bit(bits)) {
        big->main.root = add_node(&big->main);
        return big->main.root >= 0;
    }
    if (!build_small(bits, &big->low) || !build_small(bits, &big->high))
        return 0;
    /* The header's allocation size bounds the node count, as FFmpeg reads
       it; encoders round it up, so it need not match the tree exactly. */
    limit = alloc_size / 4u + ((alloc_size & 3u) ? 1u : 0u);
    if (limit == 0)
        return 0;
    big->main.limit = (limit < (uint32_t)SMK_MAX_NODES) ? (int32_t)limit : SMK_MAX_NODES;
    for (i = 0; i < 3; i++)
        big->main.cache[i] = get_bits(bits, 16);
    if (!build_body(bits, &big->main, 1, &big->low, &big->high, big->main.cache))
        return 0;
    get_bit(bits);
    return 1;
}

static void put_px(SmkFile* smk, uint32_t x, uint32_t y, uint8_t color)
{
    uint32_t s;

    if (x >= smk->coded_w || y >= smk->coded_h)
        return;
    for (s = 0; s < smk->y_scale; s++)
        smk->pixels[(y * smk->y_scale + s) * smk->out_w + x] = color;
}

static void paint_mono(SmkFile* smk, SmkBits* bits, uint32_t x, uint32_t y)
{
    int32_t clr = decode_big(bits, &smk->mclr.main);
    int32_t map = decode_big(bits, &smk->mmap.main);
    uint8_t color1 = (uint8_t)((clr >> 8) & 0xFF);
    uint8_t color0 = (uint8_t)(clr & 0xFF);
    int32_t py;
    int32_t px;

    for (py = 0; py < 4; py++) {
        for (px = 0; px < 4; px++) {
            put_px(smk, x + (uint32_t)px, y + (uint32_t)py, (map & 1) ? color1 : color0);
            map >>= 1;
        }
    }
}

static void paint_row_pair(SmkFile* smk, SmkBits* bits, uint32_t x, uint32_t y, int32_t duplicate)
{
    int32_t right = decode_big(bits, &smk->full.main);
    int32_t left = decode_big(bits, &smk->full.main);
    uint8_t col[4];
    int32_t px;
    int32_t dy;

    /* A v2 row stores the right pair first, then the left pair. */
    col[2] = (uint8_t)(right & 0xFF);
    col[3] = (uint8_t)((right >> 8) & 0xFF);
    col[0] = (uint8_t)(left & 0xFF);
    col[1] = (uint8_t)((left >> 8) & 0xFF);
    for (dy = 0; dy < (duplicate ? 2 : 1); dy++) {
        for (px = 0; px < 4; px++)
            put_px(smk, x + (uint32_t)px, y + (uint32_t)dy, col[px]);
    }
}

static void paint_full(SmkFile* smk, SmkBits* bits, uint32_t x, uint32_t y, int32_t mode)
{
    int32_t row;

    if (mode == 1) {
        int32_t top = decode_big(bits, &smk->full.main);
        int32_t bot = decode_big(bits, &smk->full.main);
        uint8_t tl = (uint8_t)(top & 0xFF);
        uint8_t tr = (uint8_t)((top >> 8) & 0xFF);
        uint8_t bl = (uint8_t)(bot & 0xFF);
        uint8_t br = (uint8_t)((bot >> 8) & 0xFF);
        int32_t py;
        int32_t px;

        for (py = 0; py < 2; py++) {
            for (px = 0; px < 2; px++) {
                put_px(smk, x + (uint32_t)px, y + (uint32_t)py, tl);
                put_px(smk, x + 2 + (uint32_t)px, y + (uint32_t)py, tr);
                put_px(smk, x + (uint32_t)px, y + 2 + (uint32_t)py, bl);
                put_px(smk, x + 2 + (uint32_t)px, y + 2 + (uint32_t)py, br);
            }
        }
        return;
    }

    for (row = 0; row < 4; row += (mode == 2 ? 2 : 1))
        paint_row_pair(smk, bits, x, y + (uint32_t)row, mode == 2);
}

static void paint_solid(SmkFile* smk, uint32_t x, uint32_t y, uint8_t color)
{
    int32_t py;
    int32_t px;

    for (py = 0; py < 4; py++) {
        for (px = 0; px < 4; px++)
            put_px(smk, x + (uint32_t)px, y + (uint32_t)py, color);
    }
}

static void paint_video(SmkFile* smk, SmkBits* bits)
{
    uint32_t bw = (smk->coded_w + 3) / 4;
    uint32_t bh = (smk->coded_h + 3) / 4;
    uint32_t blocks = bw * bh;
    uint32_t block = 0;

    while (block < blocks && !bits->over) {
        int32_t desc = decode_big(bits, &smk->block_type.main);
        int32_t kind = desc & 3;
        uint32_t run = k_run[(desc >> 2) & 63];
        uint8_t extra = (uint8_t)((desc >> 8) & 0xFF);
        int32_t mode = 0;

        /* SMK4 full blocks: 1 selects double size, 01 selects half, 00 normal. */
        if (kind == 1 && smk->is_v4) {
            if (get_bit(bits))
                mode = 1;
            else if (get_bit(bits))
                mode = 2;
        }

        while (run > 0 && block < blocks) {
            uint32_t bx = (block % bw) * 4;
            uint32_t by = (block / bw) * 4;

            if (kind == 0)
                paint_mono(smk, bits, bx, by);
            else if (kind == 1)
                paint_full(smk, bits, bx, by, mode);
            else if (kind == 3)
                paint_solid(smk, bx, by, extra);
            block++;
            run--;
        }
    }
}

static uint32_t apply_palette(SmkFile* smk, const uint8_t* p, uint32_t remaining)
{
    uint8_t old[768];
    uint32_t size;
    uint32_t pos;
    uint32_t i;

    if (remaining < 1)
        return 0;
    size = (uint32_t)p[0] * 4;
    if (size < 1 || size > remaining)
        return 0;

    memcpy(old, smk->palette, 768);
    pos = 1;
    i = 0;
    while (i < 256 && pos < size) {
        uint8_t b = p[pos++];

        if (b & 0x80) {
            i += (uint32_t)(b & 0x7F) + 1;
        } else if (b & 0x40) {
            uint32_t count = (uint32_t)(b & 0x3F) + 1;
            uint32_t src;

            if (pos >= size)
                break;
            src = p[pos++];
            while (count > 0 && i < 256) {
                if (src < 256) {
                    smk->palette[i * 3] = old[src * 3];
                    smk->palette[i * 3 + 1] = old[src * 3 + 1];
                    smk->palette[i * 3 + 2] = old[src * 3 + 2];
                }
                src++;
                i++;
                count--;
            }
        } else {
            uint8_t bl;
            uint8_t g;
            uint8_t r;

            if (pos + 1 >= size)
                break;
            /* A new entry is stored red, green, blue. */
            r = b & 0x3F;
            g = p[pos++] & 0x3F;
            bl = p[pos++] & 0x3F;
            smk->palette[i * 3] = k_palmap[r];
            smk->palette[i * 3 + 1] = k_palmap[g];
            smk->palette[i * 3 + 2] = k_palmap[bl];
            i++;
        }
    }
    return size;
}

static int32_t ensure_audio(SmkFile* smk, uint32_t bytes)
{
    uint8_t* grown;

    if (bytes <= smk->audio_cap)
        return 1;
    if (bytes > 8u * 1024u * 1024u)
        return 0;
    grown = (uint8_t*)realloc(smk->audio, bytes);
    if (!grown)
        return 0;
    smk->audio = grown;
    smk->audio_cap = bytes;
    return 1;
}

static void emit_pcm(uint8_t* out, uint32_t* filled, int32_t is16, int32_t stereo, uint32_t llo, uint32_t lhi, uint32_t rlo, uint32_t rhi)
{
    if (is16) {
        out[(*filled)++] = (uint8_t)llo;
        out[(*filled)++] = (uint8_t)lhi;
        if (stereo) {
            out[(*filled)++] = (uint8_t)rlo;
            out[(*filled)++] = (uint8_t)rhi;
        }
    } else {
        out[(*filled)++] = (uint8_t)llo;
        if (stereo)
            out[(*filled)++] = (uint8_t)rlo;
    }
}

static void add16(uint32_t* lo, uint32_t* hi, uint32_t dlo, uint32_t dhi)
{
    uint32_t sum = *lo + dlo;

    *lo = sum & 0xFF;
    *hi = (*hi + dhi + (sum >> 8)) & 0xFF;
}

static void decode_dpcm(SmkFile* smk, const uint8_t* data, uint32_t data_len, uint32_t unpacked)
{
    SmkBits bits;
    SmkTree trees[4];
    int32_t ntrees;
    int32_t i;
    int32_t is16;
    int32_t stereo;
    uint32_t bps;
    uint32_t samples;
    uint32_t filled;
    uint32_t s;
    uint32_t llo = 0;
    uint32_t lhi = 0;
    uint32_t rlo = 0;
    uint32_t rhi = 0;

    memset(trees, 0, sizeof(trees));
    bits_init(&bits, data, data_len);
    if (!get_bit(&bits))
        return;

    stereo = get_bit(&bits);
    is16 = get_bit(&bits);
    if ((stereo ? 2u : 1u) != smk->audio_channels || (is16 ? 16u : 8u) != smk->audio_bits)
        goto done;

    ntrees = (is16 ? 2 : 1) * (stereo ? 2 : 1);
    for (i = 0; i < ntrees; i++) {
        /* Same 8-bit trees as the header: a present-bit, the body, then a closing 0 bit. */
        if (!build_small(&bits, &trees[i]))
            goto done;
    }

    /*
     * Bases are stored high byte first, right channel first.
     * Deltas are the other way: low byte first, left channel first.
     */
    if (is16 && stereo) {
        rhi = (uint32_t)get_bits(&bits, 8);
        rlo = (uint32_t)get_bits(&bits, 8);
        lhi = (uint32_t)get_bits(&bits, 8);
        llo = (uint32_t)get_bits(&bits, 8);
    } else if (is16) {
        lhi = (uint32_t)get_bits(&bits, 8);
        llo = (uint32_t)get_bits(&bits, 8);
    } else if (stereo) {
        rlo = (uint32_t)get_bits(&bits, 8);
        llo = (uint32_t)get_bits(&bits, 8);
    } else {
        llo = (uint32_t)get_bits(&bits, 8);
    }

    bps = (is16 ? 2u : 1u) * (stereo ? 2u : 1u);
    if (bps == 0 || unpacked < bps || !ensure_audio(smk, unpacked))
        goto done;
    samples = unpacked / bps;
    filled = 0;
    emit_pcm(smk->audio, &filled, is16, stereo, llo, lhi, rlo, rhi);
    for (s = 1; s < samples; s++) {
        if (is16 && stereo) {
            uint32_t dll = (uint32_t)decode_small(&bits, &trees[0]);
            uint32_t dlh = (uint32_t)decode_small(&bits, &trees[1]);
            uint32_t drl = (uint32_t)decode_small(&bits, &trees[2]);
            uint32_t drh = (uint32_t)decode_small(&bits, &trees[3]);
            add16(&llo, &lhi, dll, dlh);
            add16(&rlo, &rhi, drl, drh);
        } else if (is16) {
            /* Separate statements: argument evaluation order is unspecified. */
            uint32_t dll = (uint32_t)decode_small(&bits, &trees[0]);
            uint32_t dlh = (uint32_t)decode_small(&bits, &trees[1]);
            add16(&llo, &lhi, dll, dlh);
        } else if (stereo) {
            uint32_t dl = (uint32_t)decode_small(&bits, &trees[0]);
            uint32_t dr = (uint32_t)decode_small(&bits, &trees[1]);
            llo = (llo + dl) & 0xFF;
            rlo = (rlo + dr) & 0xFF;
        } else {
            llo = (llo + (uint32_t)decode_small(&bits, &trees[0])) & 0xFF;
        }
        emit_pcm(smk->audio, &filled, is16, stereo, llo, lhi, rlo, rhi);
    }
    smk->audio_size = filled;

done:
    for (i = 0; i < 4; i++)
        tree_clear(&trees[i]);
}

static uint32_t take_audio(SmkFile* smk, const uint8_t* p, uint32_t remaining, int32_t keep)
{
    uint32_t length;
    uint32_t unpacked;
    uint32_t data_len;

    if (remaining < 4)
        return 0;
    length = rd32(p);
    if (length < 4 || length > remaining)
        return 0;

    if (!keep)
        return length;

    smk->audio_size = 0;
    if (!smk->audio_compressed) {
        data_len = length - 4;
        if (!ensure_audio(smk, data_len))
            return length;
        memcpy(smk->audio, p + 4, data_len);
        smk->audio_size = data_len;
        return length;
    }
    if (length < 8)
        return 0;
    unpacked = rd32(p + 4);
    data_len = length - 8;
    decode_dpcm(smk, p + 8, data_len, unpacked);
    return length;
}

static void decode_frame(SmkFile* smk, const uint8_t* p, uint32_t size, uint8_t type, int32_t key)
{
    uint32_t pos = 0;
    uint32_t used;
    int32_t track;
    SmkBits bits;

    smk->audio_size = 0;
    /* The three recent codes start at zero on every frame. The values stored
       while building the trees only mark which leaves read the cache. */
    smk->mmap.main.cache[0] = smk->mmap.main.cache[1] = smk->mmap.main.cache[2] = 0;
    smk->mclr.main.cache[0] = smk->mclr.main.cache[1] = smk->mclr.main.cache[2] = 0;
    smk->full.main.cache[0] = smk->full.main.cache[1] = smk->full.main.cache[2] = 0;
    smk->block_type.main.cache[0] = smk->block_type.main.cache[1] = smk->block_type.main.cache[2] = 0;
    if (key)
        memset(smk->pixels, 0, (size_t)smk->out_w * smk->out_h);

    if (type & 1) {
        used = apply_palette(smk, p + pos, size - pos);
        if (used == 0)
            return;
        pos += used;
    }

    for (track = 0; track < 7; track++) {
        if ((type & (1 << (track + 1))) == 0)
            continue;
        used = take_audio(smk, p + pos, size - pos, track == 0 && smk->audio_ok);
        if (used == 0)
            return;
        pos += used;
    }

    if (pos >= size)
        return;
    bits_init(&bits, p + pos, size - pos);
    paint_video(smk, &bits);
}

uint32_t Smk_Width(const SmkFile* smk)
{
    return smk->out_w;
}

uint32_t Smk_Height(const SmkFile* smk)
{
    return smk->out_h;
}

uint32_t Smk_FrameCount(const SmkFile* smk)
{
    return smk->frames;
}

uint64_t Smk_FrameUs(const SmkFile* smk)
{
    return smk->frame_us;
}

int32_t Smk_HasAudio(const SmkFile* smk)
{
    return smk->audio_ok;
}

uint32_t Smk_AudioRate(const SmkFile* smk)
{
    return smk->audio_rate;
}

uint32_t Smk_AudioChannels(const SmkFile* smk)
{
    return smk->audio_channels;
}

uint32_t Smk_AudioBits(const SmkFile* smk)
{
    return smk->audio_bits;
}

const uint8_t* Smk_Palette(const SmkFile* smk)
{
    return smk->palette;
}

const uint8_t* Smk_Pixels(const SmkFile* smk)
{
    return smk->pixels;
}

const uint8_t* Smk_Audio(const SmkFile* smk, uint32_t* size_bytes)
{
    if (size_bytes)
        *size_bytes = smk->audio_size;
    return smk->audio;
}

void Smk_Close(SmkFile* smk)
{
    if (!smk)
        return;
    big_clear(&smk->mmap);
    big_clear(&smk->mclr);
    big_clear(&smk->full);
    big_clear(&smk->block_type);
    free(smk->file);
    free(smk->pixels);
    free(smk->audio);
    free(smk->frame_size);
    free(smk->frame_type);
    free(smk->frame_key);
    free(smk);
}

int32_t Smk_Next(SmkFile* smk)
{
    uint32_t size;

    if (!smk || smk->frame_i >= smk->frames)
        return 0;
    size = smk->frame_size[smk->frame_i];
    if (smk->cursor > smk->file_size || size > smk->file_size - smk->cursor)
        return 0;
    decode_frame(
        smk,
        smk->file + smk->cursor,
        size,
        smk->frame_type[smk->frame_i],
        smk->frame_key[smk->frame_i]);
    smk->cursor += size;
    smk->frame_i++;
    return 1;
}

SmkFile* Smk_Open(const char* path)
{
    FILE* fp;
    int64_t file_end;
    SmkFile* smk;
    uint8_t* file = NULL;
    uint32_t file_size;
    uint32_t frames;
    uint32_t flags;
    uint32_t nphys;
    uint32_t trees_size;
    uint32_t tables;
    uint32_t i;
    int32_t rate;
    uint32_t rate_word;
    SmkBits bits;

    if (!path)
        return NULL;
    fp = fopen(path, "rb");
    if (!fp)
        return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    file_end = (int64_t)ftell(fp);
    if (file_end < 104 || file_end > 128 * 1024 * 1024) {
        fclose(fp);
        printf("intro movie: %s is not a playable Smacker file\n", path);
        return NULL;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    file_size = (uint32_t)file_end;
    file = (uint8_t*)malloc(file_size);
    if (!file || fread(file, 1, file_size, fp) != file_size) {
        free(file);
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    if (file[0] != 'S' || file[1] != 'M' || file[2] != 'K' || (file[3] != '2' && file[3] != '4')) {
        free(file);
        printf("intro movie: %s is not a playable Smacker file\n", path);
        return NULL;
    }

    smk = (SmkFile*)calloc(1, sizeof(SmkFile));
    if (!smk) {
        free(file);
        return NULL;
    }
    smk->file = file;
    smk->file_size = file_size;
    smk->is_v4 = (file[3] == '4');
    smk->coded_w = rd32(file + 4);
    smk->coded_h = rd32(file + 8);
    frames = rd32(file + 12);
    rate = (int32_t)rd32(file + 16);
    flags = rd32(file + 20);
    trees_size = rd32(file + 52);

    if (smk->coded_w == 0 || smk->coded_h == 0 || smk->coded_w > 2048 || smk->coded_h > 2048
        || frames == 0 || frames > 1000000) {
        printf("intro movie: %s is not a playable Smacker file\n", path);
        Smk_Close(smk);
        return NULL;
    }

    smk->frames = frames;
    smk->y_scale = (flags & 6) ? 2u : 1u;
    smk->out_w = smk->coded_w;
    smk->out_h = smk->coded_h * smk->y_scale;
    /* Positive: milliseconds per frame. Negative: tens of microseconds.
       Widen before negating so INT32_MIN cannot overflow. */
    if (rate > 0)
        smk->frame_us = (uint64_t)rate * 1000u;
    else if (rate < 0)
        smk->frame_us = (uint64_t)(-(int64_t)rate) * 10u;
    else
        smk->frame_us = 100000u;
    if (smk->frame_us < SMK_MIN_FRAME_US)
        smk->frame_us = SMK_MIN_FRAME_US;
    if (smk->frame_us > SMK_MAX_FRAME_US)
        smk->frame_us = SMK_MAX_FRAME_US;

    rate_word = rd32(file + 72);
    smk->audio_channels = (rate_word & 0x10000000u) ? 2u : 1u;
    smk->audio_bits = (rate_word & 0x20000000u) ? 16u : 8u;
    smk->audio_rate = rate_word & 0x00FFFFFFu;
    smk->audio_compressed = (rate_word & 0x80000000u) ? 1 : 0;
    smk->audio_ok = (rate_word & 0x40000000u) && (rate_word & 0x0C000000u) == 0 && smk->audio_rate != 0;

    nphys = frames + ((flags & 1) ? 1u : 0u);
    tables = 104 + nphys * 4 + nphys;
    if (tables < 104 || trees_size > file_size || tables > file_size - trees_size) {
        printf("intro movie: %s is not a playable Smacker file\n", path);
        Smk_Close(smk);
        return NULL;
    }

    smk->frame_size = (uint32_t*)malloc(nphys * sizeof(uint32_t));
    smk->frame_type = (uint8_t*)malloc(nphys);
    smk->frame_key = (uint8_t*)malloc(nphys);
    smk->pixels = (uint8_t*)calloc((size_t)smk->out_w * smk->out_h, 1);
    if (!smk->frame_size || !smk->frame_type || !smk->frame_key || !smk->pixels) {
        Smk_Close(smk);
        return NULL;
    }
    for (i = 0; i < nphys; i++) {
        uint32_t raw = rd32(file + 104 + i * 4);
        smk->frame_size[i] = raw & ~3u;
        smk->frame_key[i] = (uint8_t)(raw & 1u);
        smk->frame_type[i] = file[104 + nphys * 4 + i];
    }

    bits_init(&bits, file + tables, trees_size);
    if (!build_codec(&bits, &smk->mmap, rd32(file + 56))
        || !build_codec(&bits, &smk->mclr, rd32(file + 60))
        || !build_codec(&bits, &smk->full, rd32(file + 64))
        || !build_codec(&bits, &smk->block_type, rd32(file + 68))
        || bits.over) {
        printf("intro movie: %s is not a playable Smacker file\n", path);
        Smk_Close(smk);
        return NULL;
    }

    smk->cursor = tables + trees_size;
    return smk;
}
