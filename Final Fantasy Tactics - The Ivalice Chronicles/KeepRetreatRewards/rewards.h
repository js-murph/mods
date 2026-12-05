#pragma once
#include <stdint.h>
#include <string.h>

enum {
    WORLD_SIZE = 0x9ce4,
    ROSTER = 0x518,
    BAG = 0x83a8,
    ITEMS = 261,
    UNIT = 600,
    PARTY_SLOTS = 50,
    BATTLE_UNIT = 512,
    DEPLOYED = 21
};

// Match the permanent slot, character, sex, birthday, zodiac and name fields.
// Display order, job and loadout don't identify the owner of earned XP.
static int seed_unit(uint8_t *u, const uint8_t *a, int slot) {
    if (u[1] != slot || a[1] != slot || u[0] != a[0] || memcmp(u + 4, a + 4, 3) ||
        memcmp(u + 220, a + 220, 16) || memcmp(u + 284, a + 284, 2) || memcmp(u + 560, a + 560, 2))
        return 0;
    if (u[28] >= 100 || a[28] >= 100 || !u[29] || a[29] > 99 || a[29] < u[29] ||
        (a[29] == u[29] && (a[28] < u[28] || memcmp(u + 32, a + 32, 15))))
        return 0;
    for (int j = 47; j < 50; ++j)
        if (u[j] & ~a[j])
            return 0;
    for (int j = 116; j < 128; ++j)
        if ((a[j] & 15) < (u[j] & 15) || (a[j] >> 4) < (u[j] >> 4))
            return 0;
    for (int j = 128; j < 174; j += 2) {
        int spend = (a[j] | a[j + 1] << 8) - (u[j] | u[j + 1] << 8);
        int earned = (a[j + 46] | a[j + 47] << 8) - (u[j + 46] | u[j + 47] << 8);
        if (spend < 0 || earned < 0)
            return 0;
    }
    memcpy(u + 28, a + 28, 2);
    memcpy(u + 32, a + 32, 18);
    memcpy(u + 116, a + 116, 104);
    return 1;
}

// Merge only earned progression, not a battle unit wholesale. Return the number
// of changed party members. The caller supplies a disposable pre-battle world.
static int retreat_rewards(uint8_t *world, const uint8_t *first, const uint8_t *last,
                           const uint8_t *first_bag, const uint8_t *last_bag, uint64_t eligible) {
    int count = 0, bag_safe = 1;
    int gear_change[ITEMS] = {0};
    uint64_t seen = 0;
    for (int i = 0; i < DEPLOYED; ++i) {
        const uint8_t *a = first + i * BATTLE_UNIT, *b = last + i * BATTLE_UNIT;
        unsigned id = a[2];
        if (a[1] != i || id >= PARTY_SLOTS || (a[5] & 0x30) || (a[6] & 1))
            continue;
        uint8_t *u = world + ROSTER + id * UNIT;
        if (!(eligible & (UINT64_C(1) << id)) || (seen & (UINT64_C(1) << id)) || u[1] != id ||
            a[0] != u[0] || b[0] != a[0] || b[2] != id || (b[1] != i && b[1] != 255) || b[3] != a[3] ||
            memcmp(a + 8, b + 8, 2) || memcmp(a + 8, u + 5, 2)) {
            bag_safe = 0;
            continue;
        }
        seen |= UINT64_C(1) << id;
        // The bag uses the low ten bits of the item ID. A net transfer from
        // equipment to the bag isn't loot: the world already restores the gear.
        for (int k = 26; k < 40; k += 2) {
            unsigned old = (a[k] | a[k + 1] << 8) & 0x3ff, now = (b[k] | b[k + 1] << 8) & 0x3ff;
            if (old < ITEMS)
                --gear_change[old];
            if (now < ITEMS)
                ++gear_change[now];
        }
        int changed = 0;
        if (a[41] >= 1 && b[41] <= 99 && b[40] < 100 && !memcmp(u + 28, a + 40, 2) &&
            !memcmp(u + 32, a + 123, 15) && (b[41] > a[41] || (b[41] == a[41] && b[40] > a[40]))) {
            memcpy(u + 28, b + 40, 2);
            if (b[41] > a[41])
                memcpy(u + 32, b + 123, 15);
            changed = 1;
        }
        // Job levels (12 packed bytes) plus 23 spendable and 23 lifetime
        // counters. Abilities are outside this range. Keep shared JP by job.
        if (!memcmp(u + 0x74, a + 0xe4, 104) && memcmp(a + 0xe4, b + 0xe4, 104)) {
            memcpy(u + 0x74, b + 0xe4, 104);
            for (int j = 0; j < 3; ++j)
                u[0x2f + j] |= b[0x9f + j] & ~a[0x9f + j];
            changed = 1;
        }
        count += changed;
    }
    if (seen && bag_safe) {
        for (int j = 1; j < ITEMS; ++j) {
            int gain = last_bag[j] - first_bag[j];
            if (gear_change[j] < 0)
                gain += gear_change[j];
            if (gain > 0 && world[BAG + j] == first_bag[j])
                world[BAG + j] += gain;
        }
    }
    return count;
}
