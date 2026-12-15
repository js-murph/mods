// Exercise the component updates on synthetic game objects without a campaign.
#include <assert.h>
#include <string.h>
#include "overlay.c"

Object session;
uint64_t generation;
const unsigned char glyphs[256] = {0};
void house_tick(Object manager) { (void)manager; }
void chooser_tick(Object chooser) { (void)chooser; }
static Object kitten;
bool is_kitten(Object data) { return data == kitten; }

static void check_collars(void) {
    unsigned char chooser[0xd8] = {0}, party[2][0xc58] = {0};
    unsigned char fighter[0x98] = {0}, mage[0x98] = {0};
    unsigned char hunter[0x98] = {0};
    Object tags[] = {fighter, mage, hunter};
    FIELD(Object *, chooser, 0xa0) = tags;
    FIELD(int, chooser, 0x9c) = 2;
    PTR(chooser, 0xb8) = party[0];
    PTR(chooser, 0xc0) = (Object)(party+2);
    strcpy((char *)fighter+0x58, "Fighter");
    strcpy((char *)mage+0x58, "Mage");
    strcpy((char *)hunter+0x58, "Hunter");
    FIELD(int64_t, hunter, 0x90) = -1;
    FIELD(int64_t, mage, 0x90) = FIELD(int64_t, fighter, 0x90) = -1;
    FIELD(int64_t, party[0], 0xc48) = 12;
    FIELD(int64_t, party[1], 0xc48) = 23;
    FIELD(Stats, party[0], 0x6f0) = (Stats){.base = {8,4,6,3,6,4,4}};
    Stats *s = (Stats *)(party[1]+0x6f0);
    *s = (Stats){.base = {6,4,4,5,5,5,4}, .permanent = {[INT] = 2}};

    FIELD(int64_t, chooser, 0xd0) = 12;
    update_collars(chooser);
    assert(same(best.role->id, "Fighter") && same(runner_up.role->id, "Mage"));
    FIELD(int, chooser, 0x9c) = 3;
    update_collars(chooser);
    assert(same(best.role->id, "Fighter") && same(runner_up.role->id, "Hunter"));
    FIELD(int64_t, chooser, 0xd0) = 23;
    update_collars(chooser);
    assert(same(best.role->id, "Mage") && primary == 7);
    assert(same(runner_up.role->id, "Fighter"));
    s->injury[INT] = -2;
    update_collars(chooser);
    assert(same(best.role->id, "Fighter") && same(runner_up.role->id, "Mage"));
    *s = (Stats){.base = {5,5,5,5,5,5,5}};
    FIELD(int64_t, mage, 0x90) = 23;
    update_collars(chooser);
    assert(same(best.role->id, "Mage") && best.equipped);
    assert(same(runner_up.role->id, "Fighter"));
    FIELD(int64_t, fighter, 0x90) = FIELD(int64_t, hunter, 0x90) = 12;
    update_collars(chooser);
    assert(same(best.role->id, "Mage") && !runner_up.role);
    FIELD(int64_t, mage, 0x90) = 42;
    update_collars(chooser);
    assert(!best.role && !runner_up.role);
}

static void check_house(void) {
    unsigned char state[0x610] = {0}, table[0x4490] = {0}, list[24] = {0};
    unsigned char manager[64] = {0}, owner[16] = {0}, scene[40] = {0}, db[256] = {0};
    unsigned char nodes[15][32] = {0}, objects[14][256] = {0}, data[14][0xc58] = {0};
    Object residents[14];
    session = state+8;
    PTR(session, 0x598) = db;
    PTR(db, 0xf0) = nodes[14];
    PTR(nodes[14], 0) = nodes[0];
    PTR(manager, 0x18) = owner;
    PTR(owner, 8) = scene;
    PTR(scene, 0x20) = table;
    PTR(table, 0x4480) = list;
    FIELD(Object *, list, 0x10) = residents;
    FIELD(int, list, 0xc) = 14;
    for (int i = 0; i < 14; ++i) {
        residents[i] = objects[i];
        objects[i][0x88] = 1;
        PTR(objects[i], 0xe8) = scene;
        FIELD(int64_t, objects[i], 0x80) = FIELD(int64_t, nodes[i], 0x10) = i+1;
        PTR(nodes[i], 0) = nodes[i+1];
        PTR(nodes[i], 0x18) = data[i];
        FIELD(Stats, data[i], 0x6f0) = (Stats){.base = {3+i,4,5,6,7,3,4}};
    }
    PTR(objects[13], 0xe8) = NULL; // visitor
    data[12][0x7ac] = 1;           // dead
    objects[11][0x88] = 0;         // inactive
    data[10][0xbf8] = 2;           // retired
    kitten = data[9];
    FIELD(Stats, data[0], 0x6f0).permanent[STR] = 25;
    unsigned char progress[0x150] = {0};
    PTR(session, 0x5a8) = progress;
    FIELD(uint64_t, progress, 0x140) = 9*0x28;
    opened = true;
    update_house(manager);
    assert(count == 11 && cats[0].retired);
    assert(!cats[0].kitten && cats[1].kitten && !cats[1].retired);
    assert(cap == 15 && cats[9].odds[STR] == 100);
    assert(cats[9].potential == cats[10].potential);
    for (int i = 0; i < 9; ++i) assert(cats[i].total == 42-i);
    Stats *trained = &FIELD(Stats, data[9], 0x6f0);
    trained->permanent[STR] = 2;
    trained->permanent[DEX] = 8;
    trained->injury[CON] = -1;
    trained->permanent[CHA] = -4;
    trained->permanent[SPD] = 1;
    update_house(manager);
    assert(cats[0].total == 41 && cats[0].potential == 4217.5);
    assert(cats[0].odds[CON] == -2.5 && cats[0].odds[CHA] == 0);
    assert(cats[1].retired && cats[1].potential == 4200);
    assert(cats[0].kitten && !cats[1].kitten);
    kitten = NULL;
    PTR(session, 0x5a8) = NULL;
    update_house(manager);
    assert(!cats[0].kitten);
    assert(cap == 7 && cats[0].odds[SPD] == 0 && cats[0].odds[STR] == 0);
    assert(cats[0].potential == 3697.5);
    turn(1);
    turn(1);
    assert(page == 1);
    FIELD(int, list, 0xc) = 0;
    update_house(manager);
    assert(count == 0 && page == 0);
}

int main(void) {
    check_collars();
    check_house();
}
