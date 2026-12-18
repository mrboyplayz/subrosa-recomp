// NC_WRAPPERS: 140105BD0 14010E6C0 14010E9B0
/* The replication layer's outgoing encoders: the distance priority
 * 0x140105BD0 and the two delta writers 0x14010E6C0 (fixed markers) and
 * 0x14010E9B0 (adaptive). Both deltas run over the shared outgoing packet
 * writer (0x18539D3FC, 4108 bytes with the buffer), whose position, bit
 * cursor and buffer are driven directly, including a position at and past
 * the 64 KiB check, a bit cursor at the last bit of a byte, and a field
 * word that aliases the writer's own cursor words.
 *
 * The delta widths and markers (0x165D84960/64/70/74, 0x16B2A224C) come
 * from the game state and are set per case, so the small/medium/full
 * choice, the marker prefix and the zero-delta collapse are all reached.
 * The widths stay inside 1..32 so both builds shift alike. */
#include <math.h>
#include <string.h>
#include "nc.h"
#include "net_replication_encode.h"

#ifdef NC_NATIVE
#define distance_priority(d) ((unsigned int (*)(float))NC_ADDR(0x140105BD0))(d)
#define encode_delta(f, r, u, b) ((uint64_t (*)(uint32_t *, int, int, int))NC_ADDR(0x14010E6C0))(f, r, u, b)
#define encode_adaptive(f, r, u, b) ((uint64_t (*)(uint32_t *, int, int, int))NC_ADDR(0x14010E9B0))(f, r, u, b)
#elif defined(NC_CLIENT_WRAPPERS)
extern __int64 sub_140105BD0(float);
extern __int64 sub_14010E6C0(void *, int, int, int);
extern __int64 sub_14010E9B0(void *, int, int, int);
#define distance_priority(d) ((unsigned int)sub_140105BD0(d))
#define encode_delta(f, r, u, b) ((uint64_t)sub_14010E6C0((void *)(f), (r), (u), (b)))
#define encode_adaptive(f, r, u, b) ((uint64_t)sub_14010E9B0((void *)(f), (r), (u), (b)))
#else
#define distance_priority net_replication_distance_priority
#define encode_delta net_replication_encode_delta
#define encode_adaptive net_replication_encode_adaptive_delta
#endif

/* The writer state at 0x18539D3FC: position, bit, then the buffer at
 * 0x18539D404 (the original addresses the buffer from 0x18539D3A0 + 0x64). */
#define STATE ((uint8_t *)NC_ADDR(0x18539D3FC))
#define BUF ((uint8_t *)NC_ADDR(0x18539D404))
#define WRITER_BYTES 0x100Cu

static void print_writer(const char *label)
{
    int32_t position, bit;
    memcpy(&position, STATE, 4);
    memcpy(&bit, STATE + 4, 4);
    nc_line("%s pos %d bit %d", label, position, bit);
    nc_line("%s buf %016llx", label, (unsigned long long)nc_hash(BUF, 0x1004));
}

static void setup_writer(int n)
{
    int32_t position = (int32_t)(nc_rand() % (NET_BUFFER_SIZE + 40)) - 20;
    int32_t bit = (int32_t)(nc_rand() % 32) - 8;
    switch (n % 9) {
    case 0: position = NET_BUFFER_SIZE; break;          /* refuses at the check */
    case 1: position = NET_BUFFER_SIZE - 1; break;      /* a write may cross */
    case 2: position = NET_BUFFER_SIZE + 5; break;      /* past: refuses */
    case 3: position = -3; break;                       /* negative: the address runs below */
    case 4: bit = 0; break;
    case 5: bit = 7; break;
    case 6: bit = 8; break;                             /* past the byte */
    case 7: bit = -1; break;
    default: break;
    }
    memcpy(STATE, &position, 4);
    memcpy(STATE + 4, &bit, 4);
    for (int i = 0; i < 0x1004; i++)
        BUF[i] = (uint8_t)nc_rand();
}

static void set_widths(int n)
{
    static const int32_t widths[] = {1, 2, 3, 4, 5, 7, 8, 9, 12, 16, 17, 24, 31, 32};
    int32_t small = widths[nc_rand_below(14)];
    int32_t medium = widths[nc_rand_below(14)];
    int32_t small_half = 1 << (small - 1);
    int32_t medium_half = 1 << (medium - 1);
    if (n % 11 == 0) small_half = medium_half = 0;      /* degenerate ranges */
    if (n % 13 == 0) medium_half = -1;                  /* a negative half range */
    if (n % 17 == 0) small_half = 0x40000000;
    net_replication_small_delta_bits = small;
    net_replication_medium_delta_bits = medium;
    net_replication_small_delta_half = small_half;
    net_replication_medium_delta_half = medium_half;
    net_replication_delta_markers = (n % 3 == 0) ? 0 : (n % 3 == 1) ? 1 : -5;
}

static void run_distance(int n)
{
    float d;
    if (n % 4 == 0) {
        /* Every non-negative bit pattern: a negative base sends the CRT pow
           down its domain-error path, which no caller reaches (distances). */
        uint32_t bits = (uint32_t)nc_rand() & 0x7FFFFFFFu;
        memcpy(&d, &bits, 4);
    } else if (n % 4 == 1) {
        d = nc_float(0.0f, 100000.0f);
    } else if (n % 4 == 2) {
        d = nc_float(0.0f, 300.0f);                      /* around the 256 cut-off */
    } else {
        static const float near_cut[] = {255.0f, 255.5f, 256.0f, 256.5f, 255.99609375f,
                                         0.0f, -0.0f, 1.0f, 1e-45f, 3.4e38f, 1.0f/0.0f};
        d = near_cut[nc_rand_below(11)];
    }
    /* Distances are lengths: keep the sign clear and NaN out, where the
       CRT pow would take its error path into unbound imports. */
    d = fabsf(d);
    if (d != d)
        d = 1.0f;
    unsigned int result = distance_priority(d);
    uint32_t printed;
    memcpy(&printed, &d, 4);
    nc_line("distance %d bits %08x result %u", n, printed, result);
}

static void run_encoder(int n, int adaptive)
{
    setup_writer(n);
    set_widths(n);
    uint32_t field, reference;
    /* A quarter of the cases put the field word on the writer's own
       cursor words, so a write that lands on it changes the next read. */
    uint32_t *target;
    switch (n % 8) {
    case 3: target = (uint32_t *)STATE; break;
    case 4: target = (uint32_t *)(STATE + 4); break;
    default:
        field = (uint32_t)nc_rand();
        reference = (uint32_t)nc_rand();
        if (n % 5 == 0) reference = field;               /* a zero delta */
        else if (n % 5 == 1) {                          /* a delta on a range edge */
            static const int32_t steps[] = {0, 1, -1, 7, -8, 8, -9, 127, -128, 128,
                                            -129, 255, -256, 256, -257, 511, -512};
            reference = (uint32_t)((int32_t)field - steps[nc_rand_below(17)]);
        }
        target = &field;
        break;
    }
    if (n % 8 == 3 || n % 8 == 4) {
        memcpy(&field, target, 4);
        reference = (uint32_t)nc_rand();
        if (n % 6 == 0) reference = field;
    }
    int use_delta = (n % 7 == 0) ? 0 : (n % 7 == 1) ? 1 : (n % 7 == 2) ? -1 : (int)nc_rand();
    int full_bits = (int)(nc_rand() % 32) + 1;
    if (n % 19 == 0) full_bits = 32;
    if (n % 23 == 0) full_bits = 1;
    int32_t before_field = (int32_t)field;
    uint64_t result = adaptive ? encode_adaptive(target, (int)reference, use_delta, full_bits)
                               : encode_delta(target, (int)reference, use_delta, full_bits);
    nc_line("%s %d use %d bits %d ref %08x field_before %08x result %016llx field_after %08x",
            adaptive ? "adaptive" : "delta", n, use_delta, full_bits, reference,
            before_field, (unsigned long long)result, *target);
    print_writer(adaptive ? "adaptive" : "delta");
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_seed(0xC0FFEEULL);
    for (int n = 0; n < nc_cases(4000); n++) {
        nc_seed((uint64_t)n * 3 + 1);
        run_distance(n);
        nc_seed((uint64_t)n * 3 + 2);
        run_encoder(n, 0);
        nc_seed((uint64_t)n * 3 + 3);
        run_encoder(n, 1);
    }
    return 0;
}
