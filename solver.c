/*
 * solver.c - Cache Lab Bonus: reverse-engineer a cache.
 *
 * Only the cache API (cache_load / cache_store / cache_flush / report)
 * and the allowed libc calls are used.  Every probe budget stays far
 * below the 1,000,000 limit.
 */
#include "solver.h"

/* Largest number of blocks we ever put in one set. */
#define MAX_PROBE 17

/* Bases are 2^16 aligned, so they are aligned for every b + s <= 16. */
static uint32_t base_of(int round)
{
    return 0x00200000u + (uint32_t)round * 0x00010000u;
}

static int e_allowed(int e)
{
    return e == 1 || e == 2 || e == 3 || e == 4 || e == 5 || e == 6 ||
           e == 8 || e == 12 || e == 16;
}

/* Block offset bits: the first power-of-two offset that misses. */
static int find_b(void)
{
    int d, b = 0;

    cache_flush();
    cache_load(0);
    for (d = 1; d < 256; d <<= 1) {
        if (!cache_load((uint32_t)d))
            break;
        b++;
    }
    return b;
}

/*
 * capacity - How many blocks fit in one set if the set index uses s bits.
 *
 * With n blocks of the same set, round one evicts nothing while n <= E and
 * evicts at least one block as soon as n > E, so the second round misses
 * exactly when n > E.  This holds for LRU, FIFO and RANDOM alike.
 */
static int capacity(uint32_t base, int b, int s)
{
    uint32_t stride = 1u << (b + s);
    int n, m;

    for (n = 1; n <= MAX_PROBE; n++) {
        cache_flush();
        for (m = 0; m < n; m++)
            cache_load(base + (uint32_t)m * stride);
        for (m = 0; m < n; m++) {
            if (!cache_load(base + (uint32_t)m * stride))
                return n - 1;
        }
    }
    return MAX_PROBE;
}

/*
 * policy_probe - Tell LRU from FIFO.
 *
 * Fill the set with blocks 0..E-1, touch block 0 again (LRU only moves it
 * to the front), then insert a new block.  LRU then evicts block 1 and FIFO
 * evicts block 0, so re-reading block 1 or block 0 separates them.  RANDOM
 * produces both answers over enough rounds.
 */
static int policy_probe(int b, int s, int E)
{
    uint32_t stride = 1u << (b + s);
    int round, lru = 0, fifo = 0;

    for (round = 0; round < 48; round++) {
        uint32_t base = base_of(round + 2);
        int m;

        /* Round A: does block 1 survive?  Yes -> FIFO. */
        cache_flush();
        for (m = 0; m < E; m++)
            cache_load(base + (uint32_t)m * stride);
        cache_load(base);
        cache_load(base + (uint32_t)E * stride);
        if (cache_load(base + stride))
            fifo++;
        else
            lru++;

        /* Round B: does block 0 survive?  Yes -> LRU. */
        cache_flush();
        for (m = 0; m < E; m++)
            cache_load(base + (uint32_t)m * stride);
        cache_load(base);
        cache_load(base + (uint32_t)E * stride);
        if (cache_load(base))
            lru++;
        else
            fifo++;
    }

    if (lru > 0 && fifo > 0)
        return POLICY_RANDOM;
    return (lru >= fifo) ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b, s, E, best_s = 1, wa;
    int cap[10];
    uint32_t base;

    b = find_b();

    /*
     * Geometry.  For the true s the blocks of one probe share a set and the
     * measured capacity is exactly E.  For any smaller s the blocks spread
     * over several sets (capacity > E) and for any larger s they still share
     * a set (capacity == E), so the smallest s that attains the minimum is
     * the real one.
     */
    E = 99;
    for (s = 1; s <= 9; s++) {
        int e1 = capacity(base_of(0), b, s);
        int e2 = capacity(base_of(1), b, s);
        cap[s] = (e1 == e2) ? e1 : 99;
        if (cap[s] < E) {
            E = cap[s];
            best_s = s;
        }
    }
    if (!e_allowed(E)) {          /* Should not happen; keep it sane. */
        E = 1;
        best_s = 1;
    }

    /* Write allocate: flush, store to a fresh block, then read it back. */
    base = base_of(8);
    cache_flush();
    cache_store(base);
    wa = cache_load(base);

    /* Replacement policy (not graded when E == 1). */
    if (E > 1)
        report(b, best_s, E, policy_probe(b, best_s, E), wa);
    else
        report(b, best_s, E, POLICY_LRU, wa);
}
