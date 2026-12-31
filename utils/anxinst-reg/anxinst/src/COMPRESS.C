/* COMPRESS.C: Stream codec for the DOS ANNEX installer. Exposes
 * incremental encode and decode entry points. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mem.h>
#include <gcomm.h>

#define BITS 16
#define MAXCODE(n_bits) ((1L << (n_bits)) - 1)
#define FIRST 257
#define CLEAR 256
#define BIT_MASK 0x1f
#define BLOCK_MASK 0x80
#define CHECK_GAP 10000

static int d_maxbits_alloc = BITS; /* Decoder dictionary width used for allocation. */
static int d_maxbits = BITS; /* Maximum code width accepted for the current stream. */
static long d_maxmaxcode = 1L << BITS; /* Upper bound for the largest-width code. */
static unsigned short *tab_prefix[9] = { 0 }; /* Dictionary prefix codes split into allocation blocks. */
static unsigned char *de_stack = NULL; /* Stack for reversing a decoded dictionary string. */
static long d_free_ent = 0; /* Next available decoder dictionary entry. */
static int d_block_compress = BLOCK_MASK; /* Whether the stream uses dictionary clear codes. */
static int d_clear_flg = 0; /* Reset the decoder code width on the next read. */
static long d_checkpoint = CHECK_GAP; /* Input position for the next ratio check. */
static int (*get_fn)(void) = NULL; /* Callback supplying one compressed input byte. */

int zip_errno = 0; /* Status code for the current codec operation. */
char *zip_errors[11] = { /* Decode and encode status messages indexed by code. */
    "uninitialized zip processing",
    "not enough memory",
    "bad magic header",
    "reserved field or compression method",
    "EOF while processing header",
    "Invalid compressed data",
    "More data to process at close",
    "uncompressed size differs from recorded",
    "bad CRC",
    "write error",
    "generic/internal error"
};

static unsigned char rmask[8] = { 0x00, 0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3f, 0x7f }; /* Low-bit masks for unpacking variable-length codes. */

static unsigned char gbuf[BITS]; /* Compressed input block for bit extraction. */
static long d_code; /* Current decoder dictionary code. */
static long d_incode; /* Code read before following its prefix chain. */
static int d_n_bits; /* Current decoder code width. */
static long d_maxcode; /* Code limit before widening the decoder. */
static unsigned char *tab_suffix[8]; /* Dictionary suffix bytes split into allocation blocks. */
static unsigned char *stackp; /* Next position in the decoder's expansion stack. */
static long oldcode; /* Previous code used to add a dictionary entry. */
static int finchar; /* First byte of the previous decoded string. */

/* Read up to the requested byte count from the decoder input callback. */
static int read_buf(unsigned char *buf, int n)
{
    int i;
    int c;

    for (i = 0; i < n && (c = (*get_fn)()) != -1; i++) {
        buf[i] = (unsigned char)c;
    }
    return i;
}

/* Unpack the next variable-width code from the compressed input. */
static long getcode(void)
{
    unsigned long code; /* Variable-width code assembled from the input buffer. */
    static int offset = 0; /* Next bit position in the current input block. */
    static int size = 0; /* Last usable bit position in the current input block. */
    int r_off, bits;
    unsigned char *bp = gbuf;

    if (d_clear_flg > 0 || offset >= size || d_free_ent > d_maxcode) {
        if (d_free_ent > d_maxcode) {
            d_n_bits++;
            if (d_n_bits == d_maxbits)
                d_maxcode = d_maxmaxcode;
            else
                d_maxcode = MAXCODE(d_n_bits);
        }
        if (d_clear_flg > 0) {
            d_maxcode = MAXCODE(d_n_bits = 9);
            d_clear_flg = 0;
        }
        if ((size = read_buf(gbuf, d_n_bits)) <= 0)
            return -1;
        offset = 0;
        size = (size << 3) - (d_n_bits - 1);
    }
    r_off = offset;
    bits = d_n_bits;

    bp += (r_off >> 3);
    r_off &= 7;
    code = ((unsigned)*bp++ >> r_off);
    r_off = 8 - r_off;
    if ((bits -= r_off) >= 8) {
        code |= (unsigned)(*bp++ << r_off);
        r_off += 8;
        bits -= 8;
    }
    code |= (unsigned)((*bp & rmask[bits]) << r_off);
    offset += d_n_bits;

    return code;
}

static int d_started = 0; /* Whether decoder setup has completed. */

/* Allocate decoder tables sized for the input code width. */
static int init_decomp_tables(int bits)
{
    long remain;
    long hsize = 69001L;
    int i, chunk;

    if (de_stack != NULL)
        return d_maxbits_alloc;

    if (bits > BITS)
        bits = BITS;
    d_maxbits_alloc = bits;

    de_stack = (unsigned char *)alczer(8000);
    if (de_stack == NULL)
        return -1;

    if (bits >= 16)
        hsize = 69001L;
    else if (bits >= 15)
        hsize = 35023L;
    else if (bits >= 14)
        hsize = 18013L;
    else if (bits >= 13)
        hsize = 9001L;
    else
        hsize = 5003L;

    setmem(tab_suffix, sizeof(tab_suffix), 0);
    remain = 1L << bits;
    for (i = 0; i < 8 && remain > 0; i++) {
        chunk = (remain < 8192L) ? (int)remain : 8192;
        tab_suffix[i] = (unsigned char *)alczer(chunk);
        if (tab_suffix[i] == NULL)
            return -1;
        remain -= chunk;
    }

    setmem(tab_prefix, sizeof(tab_prefix), 0);
    remain = hsize;
    for (i = 0; i < 9 && remain > 0; i++) {
        chunk = (remain > 8192L) ? 8192 : (int)remain;
        tab_prefix[i] = (unsigned short *)alczer(chunk * 2);
        if (tab_prefix[i] == NULL)
            break;
        remain -= chunk;
    }

    remain = hsize - remain;
    if (remain >= 69001L) {
        chunk = 16;
        hsize = 69001L;
    } else if (remain >= 35023L) {
        chunk = 15;
        hsize = 35023L;
    } else if (remain >= 18013L) {
        chunk = 14;
        hsize = 18012L;
    } else if (remain >= 9001L) {
        chunk = 13;
        hsize = 9001L;
    } else if (remain >= 5003L) {
        chunk = 12;
        hsize = 5003L;
    } else {
        return -1;
    }

    if (d_maxbits_alloc > chunk)
        d_maxbits_alloc = chunk;

    return d_maxbits_alloc;
}

/* Release the decoder's allocated dictionary and stack. */
void free_decomp_tables(void)
{
    int i;

    if (de_stack == NULL)
        return;

    free(de_stack);
    de_stack = NULL;

    for (i = 0; i < 8; i++) {
        if (tab_suffix[i] != NULL) {
            free(tab_suffix[i]);
            tab_suffix[i] = NULL;
        }
    }

    for (i = 0; i < 9; i++) {
        if (tab_prefix[i] != NULL) {
            free(tab_prefix[i]);
            tab_prefix[i] = NULL;
        }
    }
}

/* Read the compressed stream header and initialize decoder state. */
int init_decomp(int (*fn)(void))
{
    int i;

    get_fn = fn;
    d_clear_flg = 0;
    d_checkpoint = CHECK_GAP;

    if ((*get_fn)() != 0x1f || (*get_fn)() != 0x9d)
        return -1;

    d_maxbits = (*get_fn)();
    d_block_compress = d_maxbits & BLOCK_MASK;
    d_maxbits &= BIT_MASK;

    if ((i = init_decomp_tables(d_maxbits)) < d_maxbits) {
        get_fn = NULL;
        return (i < 9) ? 8 : i;
    }

    d_maxmaxcode = 1L << d_maxbits;
    d_maxcode = MAXCODE(d_n_bits = 9);

    for (i = 255; i >= 0; i--) {
        tab_prefix[i >> 13][i & 0x1fff] = 0;
        tab_suffix[i >> 13][i & 0x1fff] = (unsigned char)i;
    }

    d_free_ent = d_block_compress ? FIRST : 256;
    stackp = de_stack;
    finchar = oldcode = getcode();
    d_started = 0;
    return 0;
}

/* Expand compressed input into the caller's output buffer. */
int read_decomp(unsigned char *buf, unsigned int len)
{
    unsigned int count = 0;

    if (!d_started) {
        if (get_fn == NULL) {
            zip_errno = 0;
            goto err_ret;
        }
        d_started = 1;
        if (oldcode == -1)
            return count;
        count++;
        *buf++ = (unsigned char)finchar;
    }

    while (1) {
        if (stackp == de_stack) {
            if ((d_code = getcode()) < 0)
                break;

            if ((d_code == CLEAR) && d_block_compress) {
                for (d_code = 255; d_code >= 0; d_code--)
                    tab_prefix[d_code >> 13][d_code & 0x1fff] = 0;
                d_clear_flg = 1;
                d_free_ent = FIRST - 1;
                if ((d_code = getcode()) == -1)
                    break;
            }
            d_incode = d_code;
            if (d_code >= d_free_ent) {
                if (d_code > d_free_ent) {
                    zip_errno = 5;
                err_ret:
                    return -1;
                }
                *stackp++ = (unsigned char)finchar;
                d_code = oldcode;
            }

            while (d_code >= 256) {
                *stackp++ = tab_suffix[d_code >> 13][d_code & 0x1fff];
                d_code = tab_prefix[d_code >> 13][d_code & 0x1fff];
            }
            *stackp++ = finchar = tab_suffix[d_code >> 13][d_code & 0x1fff];
        }

        do {
            if (count >= len)
                return count;
            count++;
            *buf++ = *--stackp;
        } while (stackp > de_stack);

        if ((d_code = d_free_ent) < d_maxmaxcode) {
            tab_prefix[d_code >> 13][d_code & 0x1fff] = (unsigned short)oldcode;
            tab_suffix[d_code >> 13][d_code & 0x1fff] = (unsigned char)finchar;
            d_free_ent = d_code + 1;
        }
        oldcode = d_incode;
    }
    return count;
}

static int c_maxbits = BITS; /* Maximum code width for the output stream. */
static long c_maxmaxcode = 1L << BITS; /* Maximum number of encoder dictionary entries. */
static unsigned short *codetab[9] = { 0 }; /* Codes assigned to populated encoder hash slots. */
static long c_hsize = 69001L; /* Number of slots used by the encoder hash table. */
static long c_free_ent = 0; /* Next available encoder dictionary entry. */
static int c_block_compress = BLOCK_MASK; /* Whether the encoder can reset its dictionary. */
static int c_clear_flg = 0; /* Whether the encoder must reset its code width. */
static long c_ratio = 0; /* Compression ratio saved at the previous checkpoint. */
static long c_checkpoint = CHECK_GAP; /* Input byte count at the next compression ratio check. */
static long in_count = 1; /* Number of input bytes consumed by the encoder. */
static int (*put_fn)(int) = NULL;
static unsigned char lmask[8] = { 0x00, 0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3f, 0x7f }; /* Masks for retaining the low bits of a partial output byte. */
static int c_started = 0; /* Whether encoder setup has completed. */

static long c_hsize_alloc; /* Allocation size of the encoder hash table. */
static int c_n_bits; /* Current encoder code width. */
static long c_maxcode; /* Code limit before the encoder increases its width. */
static long *htab[9]; /* Encoder hash table for dictionary lookups. */
static int c_offset; /* Next bit position in the compressed output buffer. */
static long bytes_out; /* Number of compressed bytes written. */
static unsigned char cbuf[BITS]; /* Pending packed encoder output. */
static int hshift; /* Shift used when hashing a dictionary key. */
static unsigned int ent; /* Code for the input sequence accumulated so far. */

/* Reset the encoder's dictionary lookup table. */
static void cl_hash(long hsize)
{
    register int i;
    register int chunk;

    for (i = 0; i < 9 && hsize >= 0; i++, hsize -= 8192L) {
        chunk = (hsize < 8192L) ? (int)hsize : 8192;
        memset(htab[i], -1, chunk * 4);
    }
}

/* Send buffered compressed bytes to the output callback. */
static int write_buf(unsigned char *buf, int n)
{
    c_offset = 0;
    bytes_out += n;
    while (n-- > 0) {
        if ((*put_fn)(*buf++) == -1)
            return -1;
    }
    return 0;
}

/* Pack an encoder code using the current bit width. */
static int output_code(unsigned int code)
{
    int r_off = c_offset;
    int bits = c_n_bits;
    unsigned char *bp = cbuf;

    bp += (r_off >> 3);
    r_off &= 7;
    *bp = (*bp & lmask[r_off]) | (code << r_off);
    bp++;
    code >>= (r_off = 8 - r_off);
    if ((bits -= r_off) >= 8) {
        *bp++ = (unsigned char)code;
        code >>= 8;
        bits -= 8;
    }
    if (bits)
        *bp = (unsigned char)code;
    if ((c_n_bits << 3) == (c_offset += c_n_bits)) {
        if (write_buf(cbuf, c_n_bits))
            return -1;
    }
    if (c_free_ent > c_maxcode || c_clear_flg > 0) {
        if (c_offset > 0) {
            if (write_buf(cbuf, c_n_bits))
                return -1;
        }
        if (c_clear_flg) {
            c_maxcode = MAXCODE(c_n_bits = 9);
            c_clear_flg = 0;
        } else {
            c_n_bits++;
            if (c_n_bits == c_maxbits)
                c_maxcode = c_maxmaxcode;
            else
                c_maxcode = MAXCODE(c_n_bits);
        }
    }
    return 0;
}

/* Recalculate the compression ratio and clear the dictionary when it
 * falls. */
static int cl_block(void)
{
    long rat;

    c_checkpoint = in_count + CHECK_GAP;
    if (in_count > 8388607L) {
        if ((rat = bytes_out >> 8) == 0)
            rat = 2147483647L;
        else
            rat = in_count / rat;
    } else {
        rat = (in_count << 8) / bytes_out;
    }
    if (rat > c_ratio) {
        c_ratio = rat;
    } else {
        c_ratio = 0;
        cl_hash(c_hsize);
        c_free_ent = FIRST;
        c_clear_flg = 1;
        if (output_code(CLEAR))
            return -1;
    }
    return 0;
}

/* Allocate the dictionary tables for the encoder. */
static int init_comp_tables(int bits)
{
    long remain;
    int i, chunk;

    if (c_maxbits > bits)
        c_maxbits = bits;
    else if (c_maxbits < 9)
        c_maxbits = 9;

    if (codetab[0] != NULL)
        return c_maxbits;

    if (c_maxbits >= 16)
        c_hsize_alloc = 69001L;
    else if (c_maxbits >= 15)
        c_hsize_alloc = 35023L;
    else if (c_maxbits >= 14)
        c_hsize_alloc = 18013L;
    else if (c_maxbits >= 13)
        c_hsize_alloc = 9001L;
    else
        c_hsize_alloc = 5003L;

    remain = c_hsize_alloc;
    for (i = 0; i < 9 && remain > 0; i++) {
        chunk = (remain > 8192L) ? 8192 : (int)remain;
        codetab[i] = (unsigned short *)alczer(chunk * 2);
        if (codetab[i] == NULL)
            break;
        htab[i] = (long *)alczer(chunk * 4);
        if (htab[i] == NULL) {
            free(codetab[i]);
            codetab[i] = NULL;
            break;
        }
        remain -= chunk;
    }

    c_hsize_alloc -= remain;
    if (c_hsize_alloc >= 69001L) {
        chunk = 16;
        c_hsize_alloc = 69001L;
    } else if (c_hsize_alloc >= 35023L) {
        chunk = 15;
        c_hsize_alloc = 35023L;
    } else if (c_hsize_alloc >= 18013L) {
        chunk = 14;
        c_hsize_alloc = 18013L;
    } else if (c_hsize_alloc >= 9001L) {
        chunk = 13;
        c_hsize_alloc = 9001L;
    } else if (c_hsize_alloc >= 5003L) {
        chunk = 12;
        c_hsize_alloc = 5003L;
    } else {
        zip_errno = 1;
        return -1;
    }

    if (c_maxbits > chunk)
        c_maxbits = chunk;
    c_maxmaxcode = 1L << c_maxbits;
    return c_maxbits;
}

/* Release the encoder's allocated tables. */
void free_comp_tables(void)
{
    int i;

    for (i = 0; i < 9 && codetab[i] != NULL; i++) {
        free(codetab[i]);
        free(htab[i]);
    }
    codetab[0] = NULL;
}

/* Initialize encoder state and begin a compressed stream. */
int init_comp(int (*fn)(int), long fsize, int bits)
{
    long fcode;

    if (init_comp_tables(bits) < 0) {
        zip_errno = 1;
        return -1;
    }

    c_block_compress = BLOCK_MASK;
    c_checkpoint = CHECK_GAP;
    put_fn = fn;

    c_hsize = 69001L;
    if (fsize < (1 << 12))
        c_hsize = 5003L;
    else if (fsize < (1 << 13))
        c_hsize = 9001L;
    else if (fsize < (1 << 14))
        c_hsize = 18013L;
    else if (fsize < (1 << 15))
        c_hsize = 35023L;
    else if (fsize < 47000L)
        c_hsize = 50021L;

    if (c_hsize > c_hsize_alloc)
        c_hsize = c_hsize_alloc;

    c_offset = 0;
    c_clear_flg = 0;
    c_ratio = 0;
    in_count = 1;
    c_checkpoint = CHECK_GAP;
    c_maxcode = MAXCODE(c_n_bits = 9);
    c_free_ent = c_block_compress ? FIRST : 256;

    hshift = 0;
    for (fcode = c_hsize; fcode < 65536L; fcode *= 2L)
        hshift++;
    hshift = 8 - hshift;

    cl_hash(c_hsize);
    c_started = 0;
    return c_maxbits;
}

/* Feed input bytes to the encoder and emit completed codes. */
int write_comp(unsigned char *buf, unsigned int len)
{
    long fcode;
    long i = 0;
    int c;
    long disp;
    unsigned int remain = len;

    if (!c_started) {
        if ((*put_fn)(0x1f) || (*put_fn)(0x9d) || (*put_fn)((unsigned char)(c_maxbits | c_block_compress))) {
            goto write_err;
        }
        bytes_out = 3;
        c_started = 1;
        remain--;
        ent = *buf++;
    }

    while (remain > 0) {
        remain--;
        c = *buf++;
        in_count++;
        fcode = ((long)c << c_maxbits) + ent;
        i = ((long)c << hshift) ^ ent;
        disp = (i != 0) ? c_hsize - i : 1L;

        while (htab[i >> 13][i & 0x1fff] >= 0) {
            if (htab[i >> 13][i & 0x1fff] == fcode) {
                ent = codetab[i >> 13][i & 0x1fff];
                goto next_char;
            }
            if ((i -= disp) < 0)
                i += c_hsize;
        }

        if (output_code(ent)) {
            goto write_err;
        }
        ent = c;
        if (c_free_ent < c_maxmaxcode) {
            codetab[i >> 13][i & 0x1fff] = (unsigned short)c_free_ent++;
            htab[i >> 13][i & 0x1fff] = fcode;
        } else if (in_count >= c_checkpoint && c_block_compress) {
            if (cl_block()) {
                goto write_err;
            }
        }
    next_char:;
    }
    return len - remain;
write_err:
    zip_errno = 9;
    return -1;
}

/* Flush pending compressed data and finish the stream. */
long close_comp(void)
{
    if (output_code(ent) || write_buf(cbuf, (c_offset + 7) / 8)) {
        zip_errno = 9;
        return -1L;
    }
    return bytes_out;
}
