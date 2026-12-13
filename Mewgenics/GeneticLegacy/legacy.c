// Steam 25143593, Windows x64. Only the adjacent saved stat arrays are used.
typedef struct {
    int base[7], permanent[7], injury[7];
} Stats;

extern const unsigned char *session;
extern double roll(double range);

static int ceiling(void) {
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

void breed(Stats *kitten, const Stats *a, const Stats *b) {
    int cap = ceiling();
    for (int i = 0; i < 7; ++i) {
        int value = kitten->base[i];
        double mean = (a->permanent[i] + b->permanent[i]) * 0.5
                    + (a->injury[i] + b->injury[i]) * 0.25;
        if (mean > 0 && value < cap) {
            double rate = value < 7 ? 12.5 : 17 - value;
            if (roll(100) < mean * rate) ++value;
        } else if (mean < 0 && value > 3) {
            if (roll(100) < -mean * 5) --value;
        }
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
