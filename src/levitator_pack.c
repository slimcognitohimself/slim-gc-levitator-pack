/* Levitator Pack: a native OpenRAC mod for Ratchet & Clank: Going Commando (NTSC-U v1.01, NTSC-U
 * v2.00 Greatest Hits and PAL).
 *
 * Adds the Levitator to the Gadgets screen's Back Packs as a third slot, after the Thruster Pack,
 * once both are owned. It is a look only: picking it puts on the Thruster Pack (its flight, fuel and
 * flames) with the Levitator's model (class 2412, the one the game puts on Clank for a Levitator
 * pad's flight). Picking the Thruster Pack again brings its own model back.
 *
 * How (rac2-decomp names; each level's addresses in addrs.h, found in each disc's level programs):
 * - The Back Packs list has room for four entries (Heli-Pack, Thruster Pack, two empty, an end of
 *   -1); the third gets the Levitator's {text, 0, 0, 8, 0}, as the Items screen has it. The row's
 *   layout block gets 3 columns and the Foot Items row's left edge, so the game draws three slots.
 * - The row's cursor code wraps after two (game code, which a mod can't change): on_pad sets the
 *   cursor just before the game reads a press so its own code lands on the third slot, with its
 *   own sound, and moves between the rows column for column.
 * - The pause menu's choice of item 8 is kept from becoming a real Levitator equip: while it is
 *   picked, g_menu_choice_table[3] says 8 too, so menu_close_and_save_choices asks for nothing.
 * - The look: the Thruster Pack's item-table row names the model its pack loads (+0x14, 608); the
 *   mod writes 2412 there while the look is on, and has the hero put the pack on again (his
 *   current[3] cleared, request[3] = 3) whenever the pack he wears isn't the model it should be:
 *   after the menu, and after a level load brings the row back to 608.
 * - The Levitator's model has three animations (the Thruster Pack's has nine). An idle hero gives a
 *   Thruster Pack one of its fidgets (g_linked_anim_pair_table_a: animations 3, 4, 8, 5, 6), which the
 *   Levitator's model hasn't; while it is worn as the Thruster Pack those become animation 1, the one
 *   the game plays on it in a Levitator pad's flight (hero_pick_linked_anim_pair has no table for 8).
 * - The preview: the Gadgets and Items screens stream their pictures from their own tables, picked by
 *   the item's row +6 (10 for the Thruster Pack and the Levitator alike). On the Gadgets screen's
 *   Levitator slot the page's stream reads the Items screen's table instead (its picture 10 is the
 *   Levitator's), and is told nothing is loaded so it reads again; anywhere else its own table is back.
 * - The Back Packs panel: the page's panels are vector shapes in the resident menu file (found by id
 *   in its table at the menu base + 0x8710, as table_find_by_id does). The dark fill (shape 0x5A)
 *   and the frame lines (0x5B) draw Back Packs with the same points as Foot Items, its left side one
 *   column in; with the third slot the left-side points take Foot Items' x (and their own height),
 *   so the panel is the same as Foot Items'. Only the Gadgets page asks for these shapes (checked in
 *   every level of each disc), the words are the same on all three discs, and a word is only
 *   written over the value it is expected to hold.
 */
#include <stddef.h>
#include <stdint.h>

#ifndef OPENRAC_MOD_TARGET_MINOR /* the build sets it from the manifest's "api" */
#define OPENRAC_MOD_TARGET_MINOR 16
#endif
#include "openrac/openrac_mod.h"

OPENRAC_MOD_DEFINE("rac2-levitator-pack", "0.1.4")

typedef struct level_addrs {
    uint32_t packs;   /* the Back Packs list (10-byte entries); the gadget page's object is 0x30 before */
    uint32_t cols;    /* its layout: s32 columns, rows; +0x10 and +0x20 the origins (f32 x, y) */
    uint32_t pause;   /* g_pause_menu_state: +0x14 the page (+0xE8 its focused object), +0x4C choices[3] */
    uint32_t ws_ptr;  /* the word the gadget page's workspace is reached from (+ disc's ws_off) */
    uint32_t items;   /* the item table (0xE0-byte rows by g_item_slot_to_record) */
    uint32_t stream;  /* the gadget page's preview stream: +0x30 its table, +0x50 the two loaded */
} level_addrs;
#include "addrs.h"

typedef struct disc_addrs {
    const char* name;
    uint32_t hero;       /* g_hero_state */
    uint32_t table3;     /* g_menu_choice_table[3]: the pack picked */
    uint32_t owned;      /* g_inventoryOwned */
    uint32_t records;    /* g_item_slot_to_record */
    uint32_t game_mode;  /* g_current_game_mode before relocate_data; old: where most levels keep it */
    uint32_t game_mode_old;
    uint32_t ws_off;     /* the workspace from *ws_ptr */
    uint32_t field;      /* the workspace's cursor (+4 row, +8 the item under it, +0xC the section) */
    uint32_t preview;    /* s32: the preview model of the item under the cursor ($gp-relative) */
    uint32_t fidgets;    /* g_linked_anim_pair_table_a: {s16 key, u8 pack animation, u8 Clank's} x 5, -1 */
    uint32_t pictures;   /* the Gadgets screen's preview table (in g_discToc); the Items screen's +0x1C8 */
    const level_addrs* levels;
} disc_addrs;

static const disc_addrs DISCS[3] = {
    {"NTSC-U disc (v1.01)", 0x189E20u, 0x1A73A4u, 0x1A7AF8u, 0x139568u, 0x1A8BB0u, 0x1A8F00u, 0x39A98u,
     0x48Cu, 0x1ADE50u, 0x1A7D48u, 0x14CEA8u, LEVELS_NTSC},
    {"NTSC-U Greatest Hits disc (v2.00)", 0x189E20u, 0x1A73A4u, 0x1A7B00u, 0x139568u, 0x1A8BB0u, 0x1A8F00u,
     0x39AF0u, 0x4FCu, 0x1ADE30u, 0x1A7D48u, 0x14CEA8u, LEVELS_NTSC2},
    {"PAL disc (SCES_516.07)", 0x189EA0u, 0x1A7424u, 0x1A7B80u, 0x1395E8u, 0x1A8C60u, 0x1A8F80u, 0x39BA0u,
     0x4FCu, 0x1ADE90u, 0x1A7DC8u, 0x14CF28u, LEVELS_PAL},
};
static const disc_addrs* D;

/* The hero (the same layout on every disc). */
#define H_MOBY3 0x1310u  /* the pack's moby (its class: +0xAA) */
#define H_ITEM3 0x1338u  /* the pack worn */
#define H_MOVE  0x2294u
#define H_REQ3  0x22D4u  /* request[3] */
#define H_CUR3  0x22F0u  /* current[3] */
#define MOVE_LEVITATE 0x82

#define THRUSTER 3
#define LEVITATOR 8
#define TEXT_LEVITATOR (-5488) /* its name, as the Items screen's list has it (every disc) */
#define MODE_PLAY 0
#define MODE_PAUSE 3
#define SEC_HAND 0
#define SEC_FOOT 1
#define SEC_PACKS 3

/* Pad report bits (clear while held). */
#define PAD_UP 0x10u
#define PAD_RIGHT 0x20u
#define PAD_DOWN 0x40u
#define PAD_LEFT 0x80u

static const openrac_api* g_api;
static openrac_mod* g_mod;
static int g_look;            /* the Levitator's look is on (kept with the save) */
static int g_level = -2;
static const level_addrs* L;  /* the level loaded now, null when it has none or isn't as expected */
static uint32_t g_cls_thruster, g_cls_levitator;
static int g_three;           /* the third slot is shown */
static int g_was_paused, g_init_frames, g_last_choice, g_t0;
static int g_cooldown, g_tries;
#define FIDGETS 5
static uint8_t g_fidget[FIDGETS]; /* the table's pack animations as the level has them */
static uint32_t g_held, g_suppress; /* pad 0's directions held (from the reports), Right kept released */
static int g_prev_sec = -1, g_prev_cur = -1;

static uint8_t rd8(uint32_t a) { return *(volatile uint8_t*)(g_api->memory + a); }
static uint16_t rd16(uint32_t a) { return *(volatile uint16_t*)(g_api->memory + a); }
static uint32_t rd32(uint32_t a) { return *(volatile uint32_t*)(g_api->memory + a); }
static void wr16(uint32_t a, uint16_t v) { *(volatile uint16_t*)(g_api->memory + a) = v; }
static void wr32(uint32_t a, uint32_t v) { *(volatile uint32_t*)(g_api->memory + a) = v; }
static void LOG(const char* s) { g_api->log(g_mod, OPENRAC_LOG_INFO, s); }

static uint32_t f32bits(float f) { union { float f; uint32_t u; } x; x.f = f; return x.u; }

static int game_mode(void) {
    uint32_t a = g_api->relocate_data(D->game_mode);
    if (!a || rd32(a) > 16u) a = D->game_mode_old;
    return (int)rd32(a);
}
static uint32_t row(int item) { return L->items + rd8(D->records + (uint32_t)item) * 0xE0u; }
static uint32_t hero(uint32_t off) { return D->hero + off; }

/* --- save data: 'L', format 1, the look ------------------------------------------------- */

static void save_look(void) {
    uint8_t data[3] = {'L', 1, (uint8_t)g_look};
    if (g_api->save_data_set) g_api->save_data_set(g_mod, data, sizeof data);
}

static void load_look(void* user) {
    uint8_t data[3] = {0, 0, 0};
    (void)user;
    g_look = 0;
    if (g_api->save_data_get && g_api->save_data_get(g_mod, data, sizeof data) == 3 && data[0] == 'L' &&
        data[1] == 1)
        g_look = data[2] == 1;
}

/* --- the level ------------------------------------------------------------------------- */

/* Takes the level's addresses when what is there is what the mod expects. */
static void enter_level(int level) {
    const level_addrs* l = level >= 0 && level < 31 && D->levels[level].packs ? &D->levels[level] : 0;
    g_level = level;
    L = 0;
    g_three = 0;
    g_prev_sec = -1;
    if (!l) return;
    L = l;
    g_cls_levitator = rd32(row(LEVITATOR) + 0x14);
    g_cls_thruster = rd32(row(THRUSTER) + 0x14);
    if (g_cls_thruster == g_cls_levitator) g_cls_thruster = 608u; /* (written by this mod before) */
    for (int i = 0; i < FIDGETS; i++) g_fidget[i] = rd8(D->fidgets + 4u * (uint32_t)i + 2);
    if ((int16_t)rd16(D->fidgets + 4 * FIDGETS) != -1 || g_fidget[0] != 3 ||
        (int16_t)rd16(l->packs + 6) != 2 || (int16_t)rd16(l->packs + 16) != THRUSTER ||
        (rd32(l->cols) != 2u && rd32(l->cols) != 3u) ||
        (rd32(l->stream + 0x30) != D->pictures && rd32(l->stream + 0x30) != D->pictures + 0x1C8) || g_cls_levitator != 2412u || g_cls_thruster != 608u) {
        LOG("this level isn't as expected: off here");
        L = 0;
    }
}

/* The Back Packs row: three slots (the Levitator's third) or the game's two. */
static void set_row(int three) {
    static const int16_t lev[5] = {TEXT_LEVITATOR, 0, 0, LEVITATOR, 0};
    int i;
    if (g_three == three && rd32(L->cols) == (three ? 3u : 2u)) return;
    for (i = 0; i < 5; i++) wr16(L->packs + 20 + 2 * (uint32_t)i, three ? (uint16_t)lev[i] : 0);
    wr32(L->cols, three ? 3u : 2u);
    wr32(L->cols + 0x10, f32bits(three ? -174.0f : -120.0f)); /* the Foot Items row's left edge */
    wr32(L->cols + 0x20, f32bits(three ? -158.0f : -105.0f));
    g_three = three;
}

/* The gadget page's workspace when the page is open with its Back Packs showing three; else 0. */
static uint32_t gadget_ws(void) {
    uint32_t page, base;
    if (!L || !g_three || game_mode() != MODE_PAUSE) return 0;
    page = rd32(L->pause + 0x14);
    if (!page || page >= 0x2000000u || rd32(page + 0xE8) != L->packs - 0x30) return 0;
    base = rd32(L->ws_ptr);
    if (!base || base >= 0x2000000u) return 0;
    return base + D->ws_off + D->field;
}

/* --- the pad: moves into and out of the third slot -------------------------------------- */

static void on_pad(void* user, int port, uint8_t* r, int size) {
    uint32_t b, held, edge, ws;
    int32_t cur, sec;
    (void)user;
    if (port != 0 || size < 2) return;
    b = (uint32_t)r[0] | (uint32_t)r[1] << 8;
    held = ~b & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT);
    edge = held & ~g_held;
    g_held = held;
    if (g_suppress && !(held & PAD_RIGHT)) g_suppress = 0;
    if (g_suppress) { r[0] |= PAD_RIGHT; if (size > 6) r[6] = 0; } /* kept released until let go */
    ws = gadget_ws();
    if (!ws || !edge || (edge & (edge - 1))) return; /* one new direction at a time */
    cur = (int32_t)rd32(ws);
    sec = (int32_t)rd32(ws + 0xC);
    if (sec == SEC_PACKS) {
        if (edge == PAD_RIGHT && cur == 1) {
            /* The game's Right wraps after two; its Left from 3 lands on the third, with its sound. */
            wr32(ws, 3);
            r[0] = (uint8_t)((r[0] | PAD_RIGHT) & ~PAD_LEFT);
            if (size > 7) { r[7] = r[6]; r[6] = 0; }
            g_suppress = 1;
        } else if (edge == PAD_LEFT && cur == 0) {
            wr32(ws, 3);
        } else if (edge == PAD_DOWN) {
            wr32(ws, (uint32_t)(cur - 1)); /* the game adds one: Foot Items' same column */
        } else if (edge == PAD_UP) {
            wr32(ws, cur <= 1 ? 0u : 1u);  /* the game adds one: Hand Items' second row, columns 1-2 */
        }
    } else if (sec == SEC_HAND && edge == PAD_DOWN && rd32(ws + 4) == 1) {
        wr32(ws, (uint32_t)(cur + 1));     /* the game takes one: Back Packs' same column */
    } else if (sec == SEC_FOOT && edge == PAD_UP) {
        wr32(ws, (uint32_t)(cur + 1));     /* the game takes one */
    }
}

/* The preview's pictures: the Items screen's for the Levitator's slot, else the page's own. */
static void set_pictures(int levitator) {
    uint32_t want = D->pictures + (levitator ? 0x1C8u : 0u);
    if (rd32(L->stream + 0x30) == want) return;
    wr32(L->stream + 0x30, want);
    wr32(L->stream + 0x50, 0xFFFFFFFFu); /* nothing loaded: the stream reads the picture again */
    wr32(L->stream + 0x54, 0xFFFFFFFFu);
}

/* The Back Packs panel's left-side points: shape, point, the game's word, the word that lines it up
 * with Foot Items' (packed: bits 0-13 x/4, bits 12-27 y, bits 28-31 the matrix). */
static const struct { uint8_t shape, point; uint32_t game, wide; } PANEL[11] = {
    {0x5A, 14, 0xFF92B2ABu, 0xFF92AD00u}, {0x5A, 16, 0xFF50B1A4u, 0xFF50ABF9u},
    {0x5A, 17, 0xFE9431A4u, 0xFE942BF9u}, {0x5A, 19, 0xFE5BB287u, 0xFE5BACDCu},
    {0x5B, 74, 0xFF9B73BBu, 0xFF9B6E84u}, {0x5B, 77, 0xFF5EB2C9u, 0xFF5EAD92u},
    {0x5B, 78, 0xFF5EB27Du, 0xFF5EAD46u}, {0x5B, 79, 0xFEB132C9u, 0xFEB12D92u},
    {0x5B, 80, 0xFEA0B27Du, 0xFEA0AD46u}, {0x5B, 81, 0xFE643373u, 0xFE642E3Cu},
    {0x5B, 82, 0xFE7D339Au, 0xFE7D2E63u},
};

static void set_panel(int wide) {
    uint32_t base = rd32(L->ws_ptr), table, count, shape[2] = {0, 0};
    if (!base || base >= 0x2000000u) return;
    table = base + 0x8710;
    if (rd32(table) != 0x485F4542u) return; /* "BE_H" */
    count = rd32(table + 0x18);
    for (uint32_t i = 0; i < count && i < 512; i++) {
        uint32_t id = rd32(table + 0x1C + 8 * i);
        if (id == 0x5A || id == 0x5B) shape[id - 0x5A] = rd32(table + 0x20 + 8 * i);
    }
    for (int i = 0; i < 11; i++) {
        uint32_t obj = shape[PANEL[i].shape - 0x5A], vtx, a, now;
        if (!obj || obj >= 0x2000000u || !(vtx = rd32(obj + 0x10)) || vtx >= 0x2000000u) continue;
        a = vtx + 4u * PANEL[i].point;
        now = rd32(a);
        if (now == (wide ? PANEL[i].game : PANEL[i].wide)) wr32(a, wide ? PANEL[i].wide : PANEL[i].game);
    }
}

/* After the game's tick: a held direction's repeats, and the cursor kept in its row. */
static void fix_cursor(void) {
    uint32_t ws = gadget_ws();
    int32_t cur, sec;
    if (!ws) { g_prev_sec = -1; set_pictures(0); return; }
    cur = (int32_t)rd32(ws);
    sec = (int32_t)rd32(ws + 0xC);
    if (sec == SEC_PACKS && g_prev_sec == SEC_PACKS &&
        ((g_prev_cur == 1 && cur == 0 && (g_held & PAD_RIGHT)) || (g_prev_cur == 0 && cur == 1 && (g_held & PAD_LEFT)))) {
        cur = 2;
        wr32(ws, 2);
        wr32(ws + 8, LEVITATOR);
        wr32(D->preview, (uint32_t)(int32_t)(int16_t)rd16(row(LEVITATOR) + 6));
    }
    if ((sec == SEC_PACKS || sec == SEC_HAND || sec == SEC_FOOT) && (cur < 0 || cur > 2)) {
        cur = cur < 0 ? 0 : 2;
        wr32(ws, (uint32_t)cur);
    }
    g_prev_sec = sec;
    g_prev_cur = cur;
    set_pictures(sec == SEC_PACKS && cur == 2);
}

/* --- the pause menu's pick -------------------------------------------------------------- */

static void pause_menu(int paused) {
    uint32_t menu3 = L->pause + 0x4C;
    if (paused && !g_was_paused) {
        g_t0 = (int)rd32(D->table3);
        g_init_frames = 15;
        g_last_choice = -1;
    }
    if (paused && g_three) {
        int c;
        if (g_init_frames > 0) {
            g_init_frames--;
            if (g_look && rd32(menu3) == THRUSTER && rd32(D->table3) == THRUSTER) wr32(menu3, LEVITATOR);
        }
        c = (int)rd32(menu3);
        g_last_choice = c;
        if (c == LEVITATOR) wr32(D->table3, LEVITATOR);          /* nothing to ask for at the close */
        else if (rd32(D->table3) == LEVITATOR) wr32(D->table3, (uint32_t)g_t0);
    }
    if (!paused && g_was_paused && g_last_choice >= 0) {
        int look = g_last_choice == LEVITATOR ? 1 : g_last_choice == THRUSTER ? 0 : g_look;
        if (rd32(D->table3) == LEVITATOR) wr32(D->table3, THRUSTER);
        if (g_last_choice == LEVITATOR && rd32(hero(H_CUR3)) != THRUSTER && !rd32(hero(H_REQ3)))
            wr32(hero(H_REQ3), THRUSTER);
        if (look != g_look) { g_look = look; save_look(); }
        g_last_choice = -1;
        g_cooldown = 0;
        g_tries = 0;
    }
    g_was_paused = paused;
}

/* --- the look -------------------------------------------------------------------------- */

static void keep_look(int mode) {
    uint32_t want = g_look && g_three ? g_cls_levitator : g_cls_thruster, moby = rd32(hero(H_MOBY3));
    int lev = want == g_cls_levitator || (moby && moby < 0x2000000u && rd16(moby + 0xAA) == (uint16_t)g_cls_levitator);
    for (int i = 0; i < FIDGETS; i++) /* before the model: never a fidget it hasn't */
        if (rd8(D->fidgets + 4u * (uint32_t)i + 2) != (lev ? 1 : g_fidget[i]))
            *(volatile uint8_t*)(g_api->memory + D->fidgets + 4u * (uint32_t)i + 2) = lev ? 1 : g_fidget[i];
    if (rd32(row(THRUSTER) + 0x14) != want) wr32(row(THRUSTER) + 0x14, want);
    if (g_cooldown > 0) { g_cooldown--; return; }
    if (mode != MODE_PLAY) return;
    if (!moby || moby >= 0x2000000u || rd32(hero(H_ITEM3)) != THRUSTER || rd32(hero(H_CUR3)) != THRUSTER ||
        rd32(hero(H_REQ3)) || rd32(hero(H_MOVE)) == MOVE_LEVITATE || rd16(moby + 0xAA) == (uint16_t)want) {
        if (moby && moby < 0x2000000u && rd16(moby + 0xAA) == (uint16_t)want) g_tries = 0;
        return;
    }
    /* Put the pack on again: the game makes its moby from the row's model. */
    wr32(hero(H_CUR3), 0);
    if (g_tries >= 1) wr32(hero(H_ITEM3), 0);
    wr32(hero(H_REQ3), THRUSTER);
    LOG(g_tries ? "pack put on again (slot cleared too)" : "pack put on again");
    if (g_tries < 4) g_tries++;
    g_cooldown = 60;
}

static void on_frame(void* user) {
    int level = g_api->loaded_level(), mode, three;
    (void)user;
    if (level != g_level) enter_level(level);
    if (!L) return;
    mode = game_mode();
    three = rd8(D->owned + THRUSTER) && rd8(D->owned + LEVITATOR);
    if (mode == MODE_PLAY || mode == MODE_PAUSE) { set_row(three); set_panel(three); }
    pause_menu(mode == MODE_PAUSE);
    fix_cursor();
    keep_look(mode);
}

/* --- loading ---------------------------------------------------------------------------- */

static int same(const char* a, const char* b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* api, openrac_mod* mod) {
    g_api = api;
    g_mod = mod;
    if (api->api_major != 1 || api->api_minor < 16) {
        api->fail(mod, "needs OpenRAC's mod interface 1.16 or newer");
        return 1;
    }
    if (!api->game || !same(api->game, "rac2") || !api->version) D = 0;
    else if (same(api->version, "ntsc")) D = &DISCS[0];
    else if (same(api->version, "ntsc2")) D = &DISCS[1];
    else if (same(api->version, "pal")) D = &DISCS[2];
    else D = 0;
    if (!D) {
        api->fail(mod, "only for Going Commando: NTSC-U v1.01, v2.00 or PAL");
        return 1;
    }
    LOG(D->name);
    api->on_frame(mod, on_frame, 0);
    api->on_pad(mod, on_pad, 0);
    api->on_save_data(mod, load_look, 0);
    load_look(0);
    return 0;
}

#ifdef OPENRAC_FREESTANDING
/* Only for a build without the C runtime (clang -ffreestanding, lld-link /noentry /nodefaultlib);
 * the SDK's CMake build links the runtime, which has its own. */
int _fltused;
int __stdcall _DllMainCRTStartup(void* h, unsigned reason, void* p) {
    (void)h; (void)reason; (void)p;
    return 1;
}
#endif
