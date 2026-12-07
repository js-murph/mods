#include "MinHook.h"
#include "rewards.h"
#include <stdio.h>
#include <windows.h>

// Steam Enhanced 24304444 only. All callbacks run synchronously on the game
// thread. No file watcher, save writer, or patches to the executable on disk.
static uint8_t *game;
static void (*finish_battle)(uintptr_t, int);
static int (*restore_checkpoint)(void);
static uint8_t before[WORLD_SIZE], rewarded[WORLD_SIZE];
static int pending;
static wchar_t logfile[MAX_PATH];

static void note(const char *s) {
    FILE *f = _wfopen(logfile, L"ab");
    if (f) {
        fprintf(f, "%s\n", s);
        fclose(f);
    }
}

static const uint8_t *checkpoint(const uint8_t *manager, unsigned offset, int kind, size_t minimum) {
    const uint8_t *p = *(const uint8_t *const *)(manager + offset);
    size_t n = *(const size_t *)(manager + offset + 8);
    return p && n >= minimum && n <= 0x180000 && !memcmp(p, "FFTI", 4) &&
                   *(const uint32_t *)(p + 4) == 0x7a && *(const uint32_t *)(p + 12) == (unsigned)kind
               ? p
               : NULL;
}

static void capture(void) {
    pending = 0;
    const uint8_t *manager = *(const uint8_t **)(game + 0x3cd9ee0);
    if (!manager)
        return;
    const uint8_t *world = checkpoint(manager, 0x3d5410, 0, 0x154 + WORLD_SIZE);
    const uint8_t *turn = checkpoint(manager, 0x3d5920, 1, 0x8d4ac + ITEMS);
    if (!world || !turn || memcmp(world + 0x154, "SC\x11\x01", 4)) {
        note("Retreat: missing world or first-turn checkpoint; skipped");
        return;
    }
    memcpy(before, world + 0x154, WORLD_SIZE);
    memcpy(rewarded, before, WORLD_SIZE);
    uint64_t eligible = 0;
    char msg[128];
    for (int i = 0; i < PARTY_SLOTS; ++i) {
        uint8_t *u = rewarded + ROSTER + i * UNIT;
        const uint8_t *a = turn + 0x8561c + i * UNIT;
        if (seed_unit(u, a, i))
            eligible |= UINT64_C(1) << i;
        else if (u[1] == i || a[1] == i) {
            snprintf(msg, sizeof(msg), "Retreat: slot %d not matched or progression incompatible; skipped this unit", i);
            note(msg);
        }
    }
    int units =
        retreat_rewards(rewarded, turn + 0x81ae8, game + 0x1853ce0, turn + 0x8d4ac, game + 0x11a7c00, eligible);
    pending = memcmp(before, rewarded, WORLD_SIZE) != 0;
    snprintf(msg, sizeof(msg), "Retreat: %d units gained since first turn; %s", units,
             pending ? "awaiting world restore" : "no bankable rewards");
    note(msg);
}

static void on_finish(uintptr_t context, int outcome) {
    pending = 0;
    // Confirmed ButtonsRetire -> battle state 0x50 -> outcome 8. Other
    // callers of this shared routine (including retries) must never bank XP.
    if (outcome == 8 && __builtin_return_address(0) == game + 0x213547)
        capture();
    finish_battle(context, outcome);
}

static int on_restore(void) {
    void *caller = __builtin_return_address(0);
    int world = *(const int *)(game + 0x2ff9efc) == 2;
    // Alternate Game Over confirmation restores the world synchronously.
    if (world && caller == game + 0x208666)
        capture();
    int eligible = pending && world && (caller == game + 0x2461c4 || caller == game + 0x208666);
    pending = 0;
    int kind = restore_checkpoint();
    uint8_t *restored = game + 0x2e80450;
    if (eligible && kind == 0 && !memcmp(restored, before, WORLD_SIZE)) {
        // Only changed bytes are applied, before the caller imports this world
        // into the playable roster. Never change the original checkpoint.
        for (int j = 0; j < WORLD_SIZE; ++j)
            if (rewarded[j] != before[j])
                restored[j] = rewarded[j];
        note("Applied retreat rewards to the restored world");
    } else if (eligible)
        note("World restore did not match the captured checkpoint; skipped");
    return kind;
}

__declspec(dllexport) void InitializeASI(void) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return;
    wchar_t *name = wcsrchr(path, L'\\');
    if (!name || _wcsicmp(name + 1, L"FFT_enhanced.exe"))
        return;
    *++name = 0;
    if (swprintf(logfile, MAX_PATH, L"%lsKeepRetreatRewards.log", path) < 0)
        return;
    game = (uint8_t *)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS64 *nt = (void *)(game + ((IMAGE_DOS_HEADER *)game)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x6a5e4a1b || nt->OptionalHeader.SizeOfImage != 0x3f9e000 ||
        memcmp(game + 0x21353d, "\xba\x08\0\0\0\xe8\x75\x42\xff\xff", 10) ||
        memcmp(game + 0x257354, "\x40\x53\x48\x83\xec\x20", 6)) {
        note("Unsupported build; disabled");
        return;
    }
    if (MH_Initialize() != MH_OK ||
        MH_CreateHook(game + 0x2077bc, (void *)on_finish, (void **)&finish_battle) != MH_OK ||
        MH_CreateHook(game + 0x257354, (void *)on_restore, (void **)&restore_checkpoint) != MH_OK ||
        MH_QueueEnableHook(game + 0x2077bc) != MH_OK || MH_QueueEnableHook(game + 0x257354) != MH_OK ||
        MH_ApplyQueued() != MH_OK) {
        note("Could not register retreat callbacks");
        return;
    }
    note("Ready for Return to World Map (Steam 24304444)");
}
