#include "draw.h"
#include "legacy.h"

typedef unsigned char *Object;
#define FIELD(type, obj, offset) (*(type *)((obj) + (offset)))
#define PTR(obj, offset) FIELD(Object, obj, offset)
extern uint64_t generation;
extern void house_tick(Object manager);
extern bool is_kitten(Object data);
extern void chooser_tick(Object chooser);
extern int (*swap_buffers)(void *dc);

static const char headings[][4] = {"STR", "DEX", "CON", "INT", "SPD", "CHA", "LCK"};
typedef struct {
    char name[32];
    int age, sex, stat[STATS], total;
    double odds[STATS], potential;
    bool kitten, retired;
} Cat;

static void copy_name(char name[32], Object data) {
    const uint16_t *s = FIELD(size_t, data, 0x30) > 7 ? FIELD(uint16_t *, data, 0x18)
                                                     : (uint16_t *)(data + 0x18);
    int len = 0, used = 0;
    while (*s && len < 30 && used < 137) {
        unsigned char c = *s < 256 ? *s : '?';
        name[len++] = c;
        used += glyphs[c];
        ++s;
    }
    if (*s) name[len++] = '.';
    name[len] = 0;
}

// No pointers into game objects survive an update. The renderer may run
// several times between simulation ticks.
static unsigned frame, house_frame, chooser_frame;
static bool opened;
static int page, count, cap;
enum { PAGE = 8 };
static Cat cats[512];

static void insert_cat(Object data) {
    Cat cat = {0};
    copy_name(cat.name, data);
    cat.sex = FIELD(int, data, 0x5c);
    cat.age = FIELD(int, session, 0x580) - FIELD(int, data, 0xc38);
    cat.kitten = is_kitten(data);
    cat.retired = data[0xbf8] & 2;
    Stats *stats = (Stats *)(data + 0x6f0);
    for (int i = 0; i < STATS; ++i) {
        cat.stat[i] = stats->base[i];
        cat.total += cat.stat[i];
        // With an identical mate, either parent supplies the same base.
        int v = cat.stat[i];
        if (v >= 3 && v <= cap) cat.odds[i] = inheritance(stats, stats, i, v, cap);
        cat.potential += 100 * (v < 3 ? 3 : v > cap ? cap : v) + cat.odds[i];
    }
    int pos = count++;
    while (pos && cats[pos-1].potential < cat.potential) {
        cats[pos] = cats[pos-1];
        --pos;
    }
    cats[pos] = cat;
}

void update_house(Object manager) {
    house_tick(manager);
    house_frame = frame + 3;
    if (!opened || !session || FIELD(uint64_t, session, -8) != generation) return;
    Object scene = PTR(PTR(manager, 0x18), 8);
    Object table = PTR(scene, 0x20);
    if (table[0x4488]) return;  // component list awaiting a refresh
    Object list = PTR(table, 0x4480);
    Object db = PTR(session, 0x598);
    count = 0;
    cap = ceiling();
    if (!list || !db) return;
    Object head = PTR(db, 0xf0);
    Object *residents = FIELD(Object *, list, 0x10);
    for (int i = 0; i < FIELD(int, list, 0xc) && count < 512; ++i) {
        Object resident = residents[i];
        if (!resident[0x88] || !PTR(resident, 0xe8)) continue;
        // Only inspect already resident database entries. The normal lookup
        // can load missing cats from the campaign.
        for (Object node = PTR(head, 0); node != head; node = PTR(node, 0)) {
            if (FIELD(int64_t, node, 0x10) != FIELD(int64_t, resident, 0x80)) continue;
            Object data = PTR(node, 0x18);
            if (data && !data[0x7ac]) insert_cat(data);
            break;
        }
    }
    if (page*PAGE >= count) page = count ? (count-1)/PAGE : 0;
}

static bool over(int x, int y, int w, int h) {
    return mouse_x >= x && mouse_x < x+w && mouse_y >= y && mouse_y < y+h;
}

static void pointer(float x, float y) {
    int w, h;
    if (!SDL_GetWindowSize(SDL_GL_GetCurrentWindow(), &w, &h) || !w || !h) return;
    mouse_x = (x*screen_w/w - (screen_w-view_w)/2)*1280/view_w;
    mouse_y = (y*screen_h/h - (screen_h-view_h)/2)*720/view_h;
}

static void turn(int delta) {
    if (page+delta >= 0 && (page+delta)*PAGE < count) page += delta;
}

static int footer(void) {
    int rows = count < 2 ? 2 : count > PAGE ? PAGE : count;
    return 158 + 56*rows;
}

static bool consume(SDL_Event *e) {
    static unsigned held;
    if (e->type == SDL_EVENT_MOUSE_BUTTON_UP && e->button.button < 32) {
        unsigned bit = 1u << e->button.button;
        if (held & bit) { held &= ~bit; return true; }
    }
    if (house_frame <= frame || !view_w || SDL_TextInputActive(SDL_GL_GetCurrentWindow())) return false;
    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN && e->button.button < 32) {
        pointer(e->button.x, e->button.y);
        if (!opened && !(e->button.button == 1 && over(360, 4, 110, 44))) return false;
        held |= 1u << e->button.button;
        if (!opened) { opened = true; page = 0; }
        else if (e->button.button == 3 || over(1116, 46, 128, 52) || !over(20, 36, 1240, footer()+28)) opened = false;
        else if (over(894, 606, 138, 48)) turn(-1);
        else if (over(1040, 606, 144, 48)) turn(1);
        return true;
    }
    if (e->type == SDL_EVENT_MOUSE_WHEEL && opened) {
        if (e->wheel.y) turn(e->wheel.y > 0 ? -1 : 1);
        return true;
    }
    if (e->type == SDL_EVENT_KEY_DOWN && !(e->key.mod & (SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI))) {
        if (e->key.key == SDLK_H) {
            if (!e->key.repeat) { opened = !opened; page = 0; }
            return true;
        }
        if (opened) {
            if (e->key.key == SDLK_ESCAPE) opened = false;
            if (e->key.key == SDLK_LEFT) turn(-1);
            if (e->key.key == SDLK_RIGHT) turn(1);
            return true;
        }
    }
    return false;
}

bool events(SDL_Event *e) {
    while (SDL_PollEvent(e)) if (!consume(e)) return true;
    return false;
}

// Input in hundredths. Keep full precision for ranking, round only for display.
static void decimal(int x, int y, double amount, bool percent, bool sign, unsigned color) {
    char buf[16], *s = buf + 15;
    *s = 0;
    if (percent) *--s = '%';
    int n = (int)((amount < 0 ? -amount : amount) + 0.5);
    if (!percent || n%100) {
        if (!percent || n%10) *--s = '0' + n%10;
        *--s = '0' + n/10%10;
        *--s = '.';
    }
    n /= 100;
    do { *--s = '0' + n%10; n /= 10; } while (n);
    if (amount < 0) *--s = '-';
    else if (sign && amount > 0) *--s = '+';
    center(x, y, s, color);
}

static void roster(void) {
    if (!opened) {
        rect(360, 4, 110, 44, ink);
        rect(363, 7, 104, 38, over(360, 4, 110, 44) ? gold : paper);
        center(415, 13, "Roster", ink);
        show(360, 4, 110, 44);
        return;
    }
    int foot = footer();
    rect(20, 36, 1240, foot+28, ink);
    text(44, 56, "HOUSE CATS", gold);
    number(220, 56, count, paper);
    text(302, 56, "Genetic potential with an identical mate", paper);
    text(865, 56, "Tink ceiling", paper);
    number(1030, 56, cap, gold);
    rect(1116, 48, 128, 46, over(1116, 46, 128, 52) ? gold : paper);
    center(1180, 58, "Close  \xd7", ink);
    rect(25, 104, 1230, foot-116, paper);
    rect(25, 104, 1230, 42, green);
    text(54, 112, "Name", white);
    center(239, 112, "Sex", white);
    center(293, 112, "Age", white);
    for (int i = 0; i < STATS; ++i) center(376+100*i, 112, headings[i], white);
    center(1060, 112, "Base", white);
    center(1180, 112, "Potential", gold);
    if (!count) center(640, 202, "No cats in the house yet", muted);
    for (int i = 0; i < PAGE && i+page*PAGE < count; ++i) {
        Cat *cat = cats + page*PAGE + i;
        int top = 146+56*i;
        if (i%2) rect(25, top, 1230, 56, stripe);
        if (over(25, top, 1230, 56)) rect(25, top, 1230, 56, 0xffe4a0);
        text(54, top+15, cat->name, ink);
        if (cat->kitten) text(30, top+(cat->retired ? 2 : 15), "K", green);
        if (cat->retired) text(30, top+(cat->kitten ? 27 : 15), "R", muted);
        center(239, top+15, cat->sex == 0 ? "M" : cat->sex == 1 ? "F" : "-", muted);
        number(293, top+15, cat->age, ink);
        for (int j = 0; j < STATS; ++j) {
            int v = cat->stat[j];
            double odds = cat->odds[j];
            int x = 376+100*j;
            number(x, top+(odds ? 2 : 15), v, ink);
            if (odds) decimal(x, top+27, odds*100, true, true, odds > 0 ? green : 0xa94133);
        }
        number(1060, top+15, cat->total, muted);
        // Round the change first so the displayed totals always add up.
        double delta = cat->potential - 100*cat->total;
        int bonus = (int)(delta + (delta < 0 ? -0.5 : 0.5));
        if (cat->potential == cats[0].potential) rect(1118, top+2, 124, 52, gold);
        decimal(1180, top+(bonus ? 2 : 15), 100*cat->total+bonus, false, false, ink);
        if (bonus) decimal(1180, top+27, bonus, false, true, bonus > 0 ? green : 0xa94133);
    }
    text(44, foot+11, "K  Kitten   /   R  Retired   /   % chance to gain or lose 1 pt", paper);
    if (count > PAGE) {
        number(748, 617, page+1, paper);
        center(788, 617, "/", gold);
        number(828, 617, (count+PAGE-1)/PAGE, paper);
        rect(894, 606, 138, 48, page ? paper : muted);
        center(963, 617, "<  Prev", ink);
        rect(1040, 606, 144, 48, (page+1)*PAGE < count ? paper : muted);
        center(1112, 617, "Next  >", ink);
    }
    if (over(26, 42, 1228, foot+16)) {
        rect(mouse_x-4, mouse_y-4, 10, 10, ink);
        rect(mouse_x-2, mouse_y-2, 6, 6, white);
    }
    show(20, 36, 1240, foot+28);
}

typedef struct { char id[16]; int primary, secondary, third; } Role;
static const Role roles[] = {
    {"Fighter", STR, SPD, CON}, {"Hunter", DEX, LCK, SPD}, {"Tank", CON, STR, CHA},
    {"Mage", INT, CHA, SPD}, {"Medic", CHA, CON, INT}, {"Thief", SPD, DEX, LCK},
    {"Monk", STR, DEX, SPD}, {"Butcher", STR, CON, SPD}, {"Druid", CHA, INT, LCK},
    {"Tinkerer", INT, DEX, SPD}, {"Necromancer", CON, CHA, INT},
    {"Psychic", INT, SPD, CHA}, {"Jester", LCK, SPD, CHA}
};
typedef struct {
    const Role *role;
    int score, x, y, radius;
    bool equipped;
} Pick;
static Pick best, runner_up;
static int primary, secondary;
static bool hovering;

static bool same(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

void update_collars(Object chooser) {
    chooser_tick(chooser);
    best = runner_up = (Pick){0};
    hovering = false;
    int64_t id = FIELD(int64_t, chooser, 0xd0);
    Object end_cat = PTR(chooser, 0xc0);
    Object cat = PTR(chooser, 0xb8);
    while (cat != end_cat && FIELD(int64_t, cat, 0xc48) != id) cat += 0xc58;
    if (cat == end_cat) return;
    // Use the chooser's pre-collar snapshot so trying on a class doesn't
    // make it win on the strength of its own stat bonuses.
    Stats *s = (Stats *)(cat + 0x6f0);
    int values[STATS];
    for (int i = 0; i < STATS; ++i)
        values[i] = s->base[i] + s->permanent[i] + s->injury[i];
    Object *tags = FIELD(Object *, chooser, 0xa0);
    for (int i = 0; i < FIELD(int, chooser, 0x9c); ++i) {
        Object tag = tags[i];
        int64_t owner = FIELD(int64_t, tag, 0x90);
        if (owner != -1 && owner != id) continue;
        int x = FIELD(double, tag, 0x78), y = FIELD(double, tag, 0x80);
        int size = (int)(56 * FIELD(double, tag, 0x88));
        if (size > 0 && size <= 90 && over(x-size, y-size, 2*size, 2*size)) hovering = true;
        const char *name = FIELD(size_t, tag, 0x70) > 15 ? FIELD(char *, tag, 0x58) : (char *)tag+0x58;
        for (unsigned j = 0; j < sizeof(roles)/sizeof(*roles); ++j) {
            const Role *r = &roles[j];
            if (!same(name, r->id)) continue;
            int score = 4*values[r->primary] + 2*values[r->secondary] + values[r->third];
            Pick pick = {r, score, x, y, size, owner == id};
            if (!best.role || score > best.score || (score == best.score && pick.equipped)) {
                if (best.role != r) runner_up = best;
                best = pick;
                primary = values[r->primary];
                secondary = values[r->secondary];
            } else if (r != best.role && (!runner_up.role || score > runner_up.score ||
                       (score == runner_up.score && pick.equipped))) {
                runner_up = pick;
            }
            break;
        }
    }
    chooser_frame = frame + 3;
}

static void border(Pick pick, unsigned color);

static void recommendation(void) {
    if (!best.role) return;
    const Role *r = best.role;
    const char *name = same(r->id, "Medic") ? "Cleric" : r->id;
    rect(632, 10, 300, 66, ink);
    rect(632, 10, 6, 66, gold);
    const char *label = best.equipped ? "Wearing: " : "Best fit: ";
    int left = 785 - (width(label) + width(name))/2;
    text(left, 16, label, paper);
    text(left+width(label), 16, name, gold);
    text(685, 44, headings[r->primary], paper);
    number(750, 44, primary, gold);
    text(800, 44, headings[r->secondary], paper);
    number(866, 44, secondary, gold);
    show(632, 10, 300, 66);
    if (runner_up.role) border(runner_up, 0xc8d5e6);
    border(best, gold);
}

static void border(Pick pick, unsigned color) {
    // Follow the actual tag target as the chooser repacks the grid. Only
    // paint corners, leaving the icon and its hit area alone.
    int radius = pick.radius;
    if (radius < 16 || radius > 90 || pick.x < radius || pick.y < radius ||
        pick.x >= 1280-radius || pick.y >= 720-radius) return;
    int arm = radius/3 + 5;
    // Leave room for the native tooltip below the pointer. Its right
    // edge stops at the window border even on the last column.
    int tip_x = mouse_x > 990 ? 990 : mouse_x;
    int tip_y = mouse_y > 494 ? 494 : mouse_y;
    for (int i = 0; i < 4; ++i) {
        int x = pick.x + (i&1 ? radius-arm : -radius);
        int y = pick.y + (i&2 ? radius-arm : -radius);
        if (hovering && x+arm >= tip_x && x < tip_x+300 &&
            y+arm >= tip_y && y < tip_y+226) continue;
        int vx = x + (i&1 ? arm-9 : 0), hy = y + (i&2 ? arm-9 : 0);
        rect(x, hy, arm, 9, ink);
        rect(vx, y, 9, arm, ink);
        rect(x+2, hy+2, arm-4, 5, color);
        rect(vx+2, y+2, 5, arm-4, color);
        show(x, hy, arm, 9);
        show(vx, y, 9, arm);
    }
}

int present(void *dc) {
    if (frame >= house_frame) opened = false;
    if ((frame < house_frame || frame < chooser_frame) && begin()) {
        float x, y;
        SDL_GetMouseState(&x, &y);
        pointer(x, y);
        if (frame < chooser_frame) recommendation();
        else roster();
        end();
    }
    ++frame;
    return swap_buffers(dc);
}
