// Steam 25143593, Windows x64. Only the adjacent saved stat arrays are used.
#include "legacy.h"

extern double roll(double range);

int ceiling(void) {
    if (!session) return 7;
    const unsigned char *progress = *(const unsigned char *const *)(session + 0x5a8);
    if (!progress) return 7;

    // NPC 2: the first completed reward is the bow. Infinite coin claims
    // don't append a record. Each finite reward is a string and a count.
    const unsigned long long *history = (const unsigned long long *)(progress + 0x138);
    unsigned long long claims = (history[1] - history[0]) / 0x28;
    if (claims < 2) return 7;
    return claims >= 9 ? 15 : 6 + (int)claims;
}

// Signed percentage chance of moving one point after parent selection.
double inheritance(const Stats *a, const Stats *b, int i, int value, int cap) {
    double mean = (a->permanent[i] + b->permanent[i]) * 0.5
                + (a->injury[i] + b->injury[i]) * 0.25;
    if (mean > 0 && value < cap) {
        double chance = mean * (value < 7 ? 12.5 : 17 - value);
        return chance > 100 ? 100 : chance;
    }
    if (mean < 0 && value > 3) return mean < -20 ? -100 : mean * 5;
    return 0;
}

void breed(Stats *kitten, const Stats *a, const Stats *b) {
    int cap = ceiling();
    for (int i = 0; i < 7; ++i) {
        int value = kitten->base[i];
        double chance = inheritance(a, b, i, value, cap);
        if (chance > 0 && roll(100) < chance) ++value;
        if (chance < 0 && roll(100) < -chance) --value;
        kitten->base[i] = value < 3 ? 3 : value > cap ? cap : value;
    }
}

void stray(Stats *cat) {
    int cap = ceiling();
    if (cap == 7) return;
    int target = 7 + (cap - 8) / 2;
    int missing = 1 + cap % 2;
    for (int i = 0; i < 7; ++i)
        if (cat->base[i] >= target) --missing;

    // Keep Appeal's roll. Promote the strongest remaining traits, rotating
    // the search so that ties don't always favour Strength.
    if (missing <= 0) return;
    int start = (int)roll(7);
    while (missing-- > 0) {
        int best = -1;
        for (int j = 0; j < 7; ++j) {
            int i = (start + j) % 7;
            if (cat->base[i] < target && (best < 0 || cat->base[i] > cat->base[best]))
                best = i;
        }
        cat->base[best] = target;
    }
}
