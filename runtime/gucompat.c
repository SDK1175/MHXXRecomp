// MHGU 1.4.0 plugins in MHXX 1.5.1: see gucompat.h. The table (game/gu2xx.h) has the ranges of code the two games
// share: the code is the same and sits elsewhere, and so do the functions it calls. A region as large as GU's
// image holds each range at GU's address, its calls out of the function written as GU has them (the target
// at GU's address), so a plugin that checks the code it is about to hook finds what it expects.
#include "gucompat.h"
#include "game/gu2xx.h"
#include "rt.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "interp.h"

#define NCODE (sizeof GU2XX_CODE / sizeof GU2XX_CODE[0])
typedef struct { uint32_t gu, xx, len; } Range;  // (offsets from the bases)
static const Range *by_gu = (const Range *)GU2XX_CODE;  // (the table: sorted by gu)
static Range by_xx[NCODE];
static uint32_t nranges;
static int state;  // 0: not built; 1: built; -1: nothing to build
static int unknown;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
_Static_assert(sizeof(Range) == sizeof GU2XX_CODE[0], "the table's rows are Ranges");

static bool is_branch(uint32_t w) { return (w & 0x0E000000u) == 0x0A000000u && (w >> 28) != 0xF; }

static const Range *range_of_xx(uint32_t xx) {
    uint32_t lo = 0, hi = nranges;  // the first range above xx
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (by_xx[mid].xx <= xx) lo = mid + 1;
        else hi = mid;
    }
    return lo && xx - by_xx[lo - 1].xx < by_xx[lo - 1].len ? &by_xx[lo - 1] : NULL;
}
static const Range *range_of_gu(uint32_t gu) {
    uint32_t lo = 0, hi = NCODE;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (by_gu[mid].gu <= gu) lo = mid + 1;
        else hi = mid;
    }
    return lo && gu - by_gu[lo - 1].gu < by_gu[lo - 1].len ? &by_gu[lo - 1] : NULL;
}
static int cmp_xx(const void *a, const void *b) {
    uint32_t x = ((const Range *)a)->xx, y = ((const Range *)b)->xx;
    return x < y ? -1 : x > y;
}

// Data the code refers to by distance (ldr rd, [pc, #n] of a literal, then add / ldr with pc): the literal shown as
// GU's, the distance from GU's address of the code to GU's of the data (plugins check such words in the code they
// hook). From MHXX's data to GU's: GU2XX_GLOBAL backwards (gucompat.c's data part, declared below).
static uint32_t global_gu(uint32_t xx);
static int pc_literals(const Range *r) {
    uint32_t lit_at[16] = {0}, n = 0;
    int k = 0;
    for (uint32_t o = 0; o < r->len; o += 4, n++) {
        uint32_t w = LD32(MAIN_BASE + r->xx + o);
        if ((w >> 28) != 0xE) continue;
        if ((w & 0x0F7F0000u) == 0x051F0000u) {  // ldr rd, [pc, #+-imm]
            uint32_t imm = w & 0xFFF, la = r->xx + o + 8 + ((w & 0x00800000u) ? imm : -imm);
            lit_at[(w >> 12) & 15] = la - r->xx < r->len ? la : 0;
            continue;
        }
        uint32_t rm = 16;
        if ((w & 0x0FF00FF0u) == 0x00800000u && ((w >> 16) & 15) == 15) rm = w & 15;           // add rd, pc, rm
        else if ((w & 0x0FF00FF0u) == 0x07900000u && ((w >> 16) & 15) == 15) rm = w & 15;      // ldr rd, [pc, rm]
        else if ((w & 0x0FF00FF0u) == 0x00800000u && (w & 15) == 15) rm = (w >> 16) & 15;      // add rd, rn, pc
        if (rm == 16 || !lit_at[rm]) continue;
        uint32_t la = lit_at[rm], t = r->xx + o + 8 + LD32(MAIN_BASE + la), gt = global_gu(t);
        if (gt) ST32(GU_SHADOW + r->gu + (la - r->xx), gt - (r->gu + o + 8)), k++;
    }
    (void)n;
    return k;
}

// ---- the game's imports. A plugin may find an import's slot (main's own table of the functions it calls in the SDK)
// by the module's header, as the loader does: the NSO's MOD0 (its offset at +4), the dynamic section, the symbols and
// the PLT relocations, and put its own function there (MHGU Utility: the controller reads, nn::hid::GetNpadState).
// The region shows such a header (at IMPORTS, past GU's code and data) for the imports below, each slot holding what
// MHXX's has; when a plugin's forge_onInit has written one, MHXX's slot gets it (gucompat_imports_sync), so the game's
// calls go to the plugin, whose own call of the slot's old value goes on to the SDK.
#define IMPORTS 0x017F0000u  // (in the region, below GU_SHADOW_SIZE: GU's code ends at 0x13f0000, its data at 0x172e600)
static const char *const IMPORT_NAMES[] = {
    "_ZN2nn3hid12GetNpadStateEPNS0_16NpadFullKeyStateERKj",
    "_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyDualStateERKj",
    "_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyLeftStateERKj",
    "_ZN2nn3hid12GetNpadStateEPNS0_17NpadJoyRightStateERKj",
    "_ZN2nn3hid12GetNpadStateEPNS0_17NpadHandheldStateERKj",
};
#define NIMPORTS (sizeof IMPORT_NAMES / sizeof IMPORT_NAMES[0])
static uint32_t imp_xx[NIMPORTS], imp_shown[NIMPORTS];  // MHXX's slot (0: none), what the region's slot was last
// A plugin may also take GU 1.4.0's slots at their fixed places (base + offset: MHGU Skill Simulator), past the region's
// end: that page is shown too, the slots in it holding what MHXX's do, and kept in step the same way.
static const uint32_t GU_GOT[NIMPORTS] = {0x1838494, 0x1838498, 0x183849c, 0x18384a0, 0x18384a4};
#define GU_GOT_PAGE 0x01838000u
// GU 1.4.0's PLT stubs for them (add ip, pc / add ip, ip / ldr pc, [ip, #x]!, 12 bytes): shown as GU has them, and a
// hook on one goes to MHXX's stub for the same import (gucompat_real) - GU CraftWheel checks them and hooks two
static const uint32_t GU_PLT[NIMPORTS] = {0x13f0af0, 0x13f0afc, 0x13f0b08, 0x13f0b14, 0x13f0b20};
static uint32_t imp_stub[NIMPORTS];  // MHXX's stub (runtime address; 0: not found)

static uint32_t arm_rot_imm(uint32_t w) { uint32_t r = ((w >> 8) & 15) * 2, v = w & 0xFF; return r ? (v >> r) | (v << (32 - r)) : v; }
static void plt_find(const Module *m) {  // MHXX's stubs whose slot is one of imp_xx
    uint32_t lo = m->base + m->text_off, hi = lo + m->text_size;
    for (uint32_t a = hi > lo + 0x80000 ? hi - 0x80000 : lo; a + 12 <= hi; a += 4) {
        uint32_t w0 = LD32(a), w1 = LD32(a + 4), w2 = LD32(a + 8);
        if ((w0 & 0xFFFFF000u) != 0xE28FC000u || (w1 & 0xFFFFF000u) != 0xE28CC000u || (w2 & 0xFFFFF000u) != 0xE5BCF000u) continue;
        uint32_t got = a + 8 + arm_rot_imm(w0) + arm_rot_imm(w1) + (w2 & 0xFFF);
        for (uint32_t k = 0; k < NIMPORTS; k++)
            if (imp_xx[k] == got) imp_stub[k] = a;
    }
}

static void imports_show(void) {
    const Module *m = &g_modules[0];
    uint32_t jmprel = 0, pltsz = 0;
    for (uint32_t d = m->dynamic; d && LD32(d); d += 8) {
        if (LD32(d) == 23) jmprel = m->base + LD32(d + 4);  // DT_JMPREL
        if (LD32(d) == 2) pltsz = LD32(d + 4);              // DT_PLTRELSZ
    }
    int found = 0;
    for (uint32_t i = 0; jmprel && i < pltsz / 8 && m->symtab && m->strtab; i++) {
        uint32_t off = LD32(jmprel + 8 * i), info = LD32(jmprel + 8 * i + 4), si = info >> 8;
        if ((info & 0xFF) != 22 || si >= m->nsyms) continue;  // R_ARM_JUMP_SLOT
        uint32_t name = LD32(m->symtab + 16 * si);
        if (name >= m->strsz) continue;
        const char *n = G2H(m->strtab + name);
        for (uint32_t k = 0; k < NIMPORTS; k++)
            if (!imp_xx[k] && !strcmp(n, IMPORT_NAMES[k])) imp_xx[k] = m->base + off, found++;
    }
    // the header: MOD0 at IMPORTS, the dynamic section at +0x40, the symbols at +0x100, their names at +0x200, the
    // relocations at +0x800, the slots at +0x900 (offsets from the region's base, as a module's are from its own)
    const uint32_t mod0 = IMPORTS, dyn = mod0 + 0x40, sym = mod0 + 0x100, str = mod0 + 0x200, rel = mod0 + 0x800,
                   slot = mod0 + 0x900;
    ST32(GU_SHADOW + 4, mod0);
    memcpy(G2H(GU_SHADOW + mod0), "MOD0", 4);
    ST32(GU_SHADOW + mod0 + 4, dyn - mod0);
    uint32_t tags[][2] = {{5, str}, {6, sym}, {23, rel}, {2, 0}, {20, 17}, {0, 0}};  // STRTAB SYMTAB JMPREL PLTRELSZ PLTREL
    uint32_t nrel = 0, at = 1;
    ST8(GU_SHADOW + str, 0);
    for (uint32_t k = 0; k < NIMPORTS; k++) {
        if (!imp_xx[k]) continue;
        size_t l = strlen(IMPORT_NAMES[k]) + 1;
        memcpy(G2H(GU_SHADOW + str + at), IMPORT_NAMES[k], l);
        ST32(GU_SHADOW + sym + 16 * (nrel + 1), at);  // (st_name; the rest 0)
        at += (uint32_t)l;
        ST32(GU_SHADOW + rel + 8 * nrel, slot + 4 * k);
        ST32(GU_SHADOW + rel + 8 * nrel + 4, (nrel + 1) << 8 | 22);
        imp_shown[k] = LD32(imp_xx[k]);
        {  // GU's stub words: slot GU_GOT[k] from GU_PLT[k] (add ip, pc, #0x400000; add ip, ip, #0x47000; ldr pc, [ip, #x]!)
            uint32_t x = GU_GOT[k] - (GU_PLT[k] + 8 + 0x400000 + 0x47000);
            ST32(GU_SHADOW + GU_PLT[k], 0xE28FC604u), ST32(GU_SHADOW + GU_PLT[k] + 4, 0xE28CCA47u);
            ST32(GU_SHADOW + GU_PLT[k] + 8, 0xE5BCF000u | (x & 0xFFF));
        }
        ST32(GU_SHADOW + slot + 4 * k, imp_shown[k]);
        ST32(GU_SHADOW + GU_GOT[k], imp_shown[k]);
        nrel++;
    }
    tags[3][1] = nrel * 8;
    for (uint32_t i = 0; i < sizeof tags / sizeof tags[0]; i++) ST32(GU_SHADOW + dyn + 8 * i, tags[i][0]), ST32(GU_SHADOW + dyn + 8 * i + 4, tags[i][1]);
    plt_find(m);
    if (found) LOG("[forge] plugins for MHGU: %d of the game's controller imports shown where a plugin looks for them "
                   "(stubs: %x %x %x %x %x)\n", found, imp_stub[0], imp_stub[1], imp_stub[2], imp_stub[3], imp_stub[4]);
}

void gucompat_imports_sync(const char *plugin) {
    if (state <= 0) return;
    for (uint32_t k = 0; k < NIMPORTS; k++) {
        if (!imp_xx[k]) continue;
        uint32_t v = LD32(GU_SHADOW + IMPORTS + 0x900 + 4 * k);
        if (v == imp_shown[k]) v = LD32(GU_SHADOW + GU_GOT[k]);
        if (v == imp_shown[k]) continue;
        LOG("[forge] %s takes the game's import %s (its slot: %08x -> %08x)\n", plugin, IMPORT_NAMES[k], LD32(imp_xx[k]), v);
        ST32(imp_xx[k], v);
        imp_shown[k] = v;
        ST32(GU_SHADOW + IMPORTS + 0x900 + 4 * k, v), ST32(GU_SHADOW + GU_GOT[k], v);  // (both show it now)
    }
}

// Slots of GU's vtables a plugin reads from the region (base + offset) to compare with a pointer to GU's code it built
// from the same base (gucompat_fix_plugin: region_slot). The region shows them holding the region's address of GU's
// twin of the function MHXX's slot points at: the plugin's sum, not MHXX's real pointer, is what it compares with.
#define NSLOTS 64
static uint32_t slots[NSLOTS], nslots;
static const Range *range_of_xx(uint32_t xx);
static uint32_t global_xx(uint32_t gu);
static void slot_show(uint32_t gu) {
    uint32_t xx = global_xx(gu), w = xx ? LD32(MAIN_BASE + xx) : 0;
    const Range *r = w - MAIN_BASE < 0x02000000u ? range_of_xx(w - MAIN_BASE) : NULL;
    if (r && gu + 4 <= GU_SHADOW_SIZE) ST32(GU_SHADOW + gu, GU_SHADOW + r->gu + (w - MAIN_BASE - r->xx));
}

bool gucompat_build(void) {
    pthread_mutex_lock(&lock);
    if (state) { pthread_mutex_unlock(&lock); return state > 0; }
    const Module *main = &g_modules[0];
    for (uint32_t i = 0; i < NCODE; i++) {  // (all of them or none: the two lookups share the table)
        const Range *r = &by_gu[i];
        if ((uint64_t)r->gu + r->len > GU_SHADOW_SIZE || (uint64_t)r->xx + r->len > main->text_size) break;
        by_xx[nranges++] = *r;
    }
    if (!NCODE || nranges != NCODE) {
        nranges = 0, state = -1;
        pthread_mutex_unlock(&lock);
        LOG("[forge] plugins for MHGU: the table of addresses does not fit this game: not translated\n");
        return false;
    }
    qsort(by_xx, nranges, sizeof by_xx[0], cmp_xx);
    plat_commit(GUEST_BASE + GU_SHADOW, GU_SHADOW_SIZE);
    kernel_map_region(GU_SHADOW, GU_SHADOW_SIZE, 3, 5);
    plat_commit(GUEST_BASE + GU_SHADOW + GU_GOT_PAGE, 0x1000);  // (GU's import slots: imports_show)
    kernel_map_region(GU_SHADOW + GU_GOT_PAGE, 0x1000, 4, 3);
    uint32_t bytes = 0;
    for (uint32_t i = 0; i < nranges; i++) {
        const Range *r = &by_xx[i];
        bytes += r->len;
        for (uint32_t o = 0; o < r->len; o += 4) {
            uint32_t w = LD32(MAIN_BASE + r->xx + o);
            if (is_branch(w)) {  // a call or jump out of the function: to GU's address of the target, when it is known
                uint32_t t = r->xx + o + 8 + (uint32_t)((int32_t)(w << 8) >> 6);
                const Range *tr = t - r->xx < r->len ? NULL : range_of_xx(t);  // (inside the range: the same distance)
                if (tr) w = (w & 0xFF000000u) | ((((t - tr->xx + tr->gu) - (r->gu + o) - 8) >> 2) & 0xFFFFFFu);
            }
            ST32(GU_SHADOW + r->gu + o, w);
        }
    }
    int lits = 0;
    for (uint32_t i = 0; i < nranges; i++) lits += pc_literals(&by_xx[i]);
    imports_show();
    for (uint32_t i = 0; i < sizeof GU2XX_DATA / sizeof GU2XX_DATA[0]; i++)
        if ((uint64_t)GU2XX_DATA[i].gu + GU2XX_DATA[i].len <= GU_SHADOW_SIZE && kernel_mapped(MAIN_BASE + GU2XX_DATA[i].xx, GU2XX_DATA[i].len))
            memcpy(G2H(GU_SHADOW + GU2XX_DATA[i].gu), G2H(MAIN_BASE + GU2XX_DATA[i].xx), GU2XX_DATA[i].len);
    for (uint32_t i = 0; i < sizeof GU2XX_WORD / sizeof GU2XX_WORD[0]; i++)
        if (GU2XX_WORD[i].gu + 4 <= GU_SHADOW_SIZE) ST32(GU_SHADOW + GU2XX_WORD[i].gu, GU2XX_WORD[i].word);
    for (uint32_t i = 0; i < nslots; i++) slot_show(slots[i]);
    state = 1;
    pthread_mutex_unlock(&lock);
    LOG("[forge] plugins for MHGU: %u ranges (%u bytes) of the game are shown at their MHGU 1.4.0 addresses (%08x), %d data references as GU has them\n",
        nranges, bytes, GU_SHADOW, lits);
    return true;
}

// The word at this GU address in the region is GU's own (GU2XX_WORD), not MHXX's code shown at it
bool gucompat_shown_as_gu(uint32_t a) {
    for (uint32_t i = 0; i < sizeof GU2XX_WORD / sizeof GU2XX_WORD[0]; i++)
        if (GU2XX_WORD[i].gu == a - GU_SHADOW) return true;
    return false;
}

uint32_t gucompat_real(uint32_t a) {
    uint32_t gu = a - GU_SHADOW;
    for (uint32_t k = 0; state > 0 && k < NIMPORTS; k++)  // (a PLT stub of GU's: MHXX's for the same import)
        if (imp_stub[k] && gu - GU_PLT[k] < 12) return imp_stub[k] + (gu - GU_PLT[k]);
    const Range *r = state > 0 ? range_of_gu(gu) : NULL;
    if (r) return MAIN_BASE + r->xx + (gu - r->gu);
    if (__atomic_add_fetch(&unknown, 1, __ATOMIC_RELAXED) <= 16)
        LOG("[forge] MHGU address %x (main+%x) is not in the table of addresses for MHXX (runtime/game/gu2xx.h)\n", gu + MAIN_BASE, gu);
    return 0;
}

void gucompat_mirror(uint32_t real, uint32_t n) {
    if (state <= 0) return;
    for (uint32_t k = 0; k < n; k++) {
        const Range *r = range_of_xx(real + k - MAIN_BASE);
        if (r) ST8(GU_SHADOW + r->gu + (real + k - MAIN_BASE - r->xx), LD8(real + k));
    }
}

int gucompat_unknown(void) { return __atomic_load_n(&unknown, __ATOMIC_RELAXED); }

// ---- data. A plugin reaches the game's data the same way (the base plus GU's offset), and compares what it reads
// there with such sums (an object's vtable: "is this a monster?"). The region can't stand in for data that changes or
// for addresses the game itself holds, so the plugin's own constants are changed where it is loaded: an offset into
// GU's data becomes the one that, added to the region's base, gives the address in MHXX.
#define NGLOBAL (sizeof GU2XX_GLOBAL / sizeof GU2XX_GLOBAL[0])
static uint32_t global_xx(uint32_t gu) {
    uint32_t lo = 0, hi = NGLOBAL;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (GU2XX_GLOBAL[mid].gu <= gu) lo = mid + 1;
        else hi = mid;
    }
    if (!lo || gu > GU2XX_GLOBAL[lo - 1].last + 0x40) return 0;
    return GU2XX_GLOBAL[lo - 1].xx + (gu - GU2XX_GLOBAL[lo - 1].gu);
}

static uint32_t by_xx_global[sizeof GU2XX_GLOBAL / sizeof GU2XX_GLOBAL[0]];  // indexes into GU2XX_GLOBAL, by xx
static int cmp_global_xx(const void *a, const void *b) {
    uint32_t x = GU2XX_GLOBAL[*(const uint32_t *)a].xx, y = GU2XX_GLOBAL[*(const uint32_t *)b].xx;
    return x < y ? -1 : x > y;
}
static uint32_t global_gu(uint32_t xx) {
    static bool sorted;
    if (!sorted) {
        for (uint32_t i = 0; i < NGLOBAL; i++) by_xx_global[i] = i;
        qsort(by_xx_global, NGLOBAL, sizeof by_xx_global[0], cmp_global_xx);
        sorted = true;
    }
    uint32_t lo = 0, hi = NGLOBAL;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (GU2XX_GLOBAL[by_xx_global[mid]].xx <= xx) lo = mid + 1;
        else hi = mid;
    }
    if (!lo) return 0;
    uint32_t i = by_xx_global[lo - 1], gu = GU2XX_GLOBAL[i].gu + (xx - GU2XX_GLOBAL[i].xx);
    return gu <= GU2XX_GLOBAL[i].last + 0x40 ? gu : 0;
}

// The address in MHXX of GU's data at main + gu, 0: not one the table knows (mhxx_gu_data: for a plugin that computes
// the address at run time, which gucompat_fix_plugin can't find in its code)
uint32_t gucompat_data(uint32_t gu) {
    uint32_t xx = global_xx(gu);
    return xx ? MAIN_BASE + xx : 0;
}

// The address in MHXX of GU's code at main + gu, 0: not in the table (mhxx_gu_code: for a plugin that compares a
// function pointer it read from the game, MHXX's real one, with one of GU's)
uint32_t gucompat_code(uint32_t gu) {
    const Range *r = range_of_gu(gu);
    return r ? MAIN_BASE + r->xx + (gu - r->gu) : 0;
}

static bool shown_data(uint32_t gu) {  // (data the region shows as GU's: the build id)
    for (uint32_t i = 0; i < sizeof GU2XX_DATA / sizeof GU2XX_DATA[0]; i++)
        if (gu - GU2XX_DATA[i].gu < GU2XX_DATA[i].len) return true;
    return false;
}

// ---- GU code pointers a plugin compares with pointers it read from the game (a vtable's slots: the IAI SLASH HELM
// BREAKER mod checks 30 of them before it hooks anything). It builds them as its main + a GU code offset, and main is
// the region (GU's code as GU has it), while the game's vtables hold MHXX's real code: they never matched. Such an
// offset is given so that main + it is MHXX's twin of that code. Told apart from a hook target or a read of GU's code
// (which want the region) by what is done with it: added to another register (the main) and then only compared, never
// read through. The plugin's two forms:
//   movw / movt rd, #off; add ra, rbase, rd; [add rb, ra, #imm;] cmp rx, ra|rb    -> off changed
//   add ra, rbase, #i1; add ra, ra, #i2; cmp rx, ra (rbase a main of the first form) -> movw / movt ra, #real
static int arm_reg_written(uint32_t u) {  // the register an instruction writes, or -1 (data processing, loads)
    if ((u >> 28) == 0xF) return -1;
    if ((u & 0x0C000000u) == 0x00000000u) {
        if ((u & 0x0F900000u) == 0x01100000u) return -1;  // (tst teq cmp cmn)
        if ((u & 0x0E000090u) == 0x00000090u && (u & 0x60u)) return (u & 0x00100000u) ? (int)((u >> 12) & 15) : -1;
        return (int)((u >> 12) & 15);
    }
    if ((u & 0x0C000000u) == 0x04000000u) return (u & 0x00100000u) ? (int)((u >> 12) & 15) : -1;  // ldr / str
    return -1;
}
static uint32_t arm_imm(uint32_t u) {
    uint32_t v = u & 0xFF, rot = ((u >> 8) & 15) * 2;
    return rot ? (v >> rot) | (v << (32 - rot)) : v;
}
// main + gu as MHXX's real code, 0: not mapped
static uint32_t real_code(uint32_t gu) {
    const Range *r = range_of_gu(gu);
    return r ? MAIN_BASE + r->xx + (gu - r->gu) : 0;
}
// The compares fix_code_pointers changed the pointer of (their other operand: MHXX's real one, so a vtable slot read
// for them stays MHXX's): gucompat_fix_plugin's region_slot leaves those alone
static uint32_t cmp_fixed[256], ncmp_fixed;
static bool cmp_was_fixed(uint32_t c) {
    for (uint32_t i = 0; i < ncmp_fixed; i++)
        if (cmp_fixed[i] == c) return true;
    return false;
}
static int fix_code_pointers(const char *name, uint32_t text, uint32_t size) {
    int n = 0;
    uint32_t bases[16] = {0};  // a register used as the main: the last address it was seen at (for the second form)
    for (uint32_t a = text; a + 8 <= text + size; a += 4) {
        uint32_t w = LD32(a);
        if ((w & 0x0FF00000u) != 0x03000000u || (w >> 28) != 0xE) continue;  // movw rd, #lo
        uint32_t rd = (w >> 12) & 15, b = 0, t = 0;
        for (uint32_t c = a + 4; c < a + 20 && c + 4 <= text + size; c += 4) {
            uint32_t u = LD32(c);
            if (arm_reg_written(u) != (int)rd) continue;
            if ((u & 0x0FF00000u) == 0x03400000u && (u >> 28) == 0xE) b = c, t = u;
            break;
        }
        if (!b) continue;
        uint32_t v = (((t >> 4) & 0xF000u) | (t & 0xFFFu)) << 16 | ((w >> 4) & 0xF000u) | (w & 0xFFFu);
        if (v < 0x10000 || v >= g_modules[0].text_size || !range_of_gu(v)) continue;
        int32_t off[16];
        bool in[16] = {0}, added = false, bad = false;
        int cmps = 0, base = -1;
        int32_t seen[8];
        uint32_t seen_at[8];
        in[rd] = true, off[rd] = 0;
        for (uint32_t c = b + 4; c < b + 4 + 4 * 40 && c + 4 <= text + size && !bad; c += 4) {
            uint32_t u = LD32(c);
            if ((u & 0x0E000000u) == 0x0A000000u || (u & 0x0FFFFFF0u) == 0x012FFF10u) break;  // (a branch: as far as it goes)
            uint32_t un = (u >> 16) & 15, um = u & 15, ud = (u >> 12) & 15;
            if ((u & 0x0FF0F010u) == 0x01500000u && !(u & 0xFF0u)) {  // cmp rn, rm
                int r = in[un] ? (int)un : in[um] ? (int)um : -1;
                if (r >= 0 && cmps < 8) seen_at[cmps] = c, seen[cmps++] = off[r];
                continue;
            }
            if ((u & 0x0FE00FF0u) == 0x00800000u && (in[un] != in[um])) {  // add rd, rn, rm (one of them the offset)
                off[ud] = off[in[un] ? un : um], in[ud] = true, added = true;
                base = in[un] ? (int)um : (int)un;
                continue;
            }
            if ((u & 0x0FE00000u) == 0x02800000u && in[un] && (u >> 28) == 0xE) {  // add rd, rn, #imm
                off[ud] = off[un] + (int32_t)arm_imm(u), in[ud] = true;
                continue;
            }
            if ((u & 0x0C000000u) == 0x04000000u && (in[un] || (!(u & 0x02000000u) ? false : in[um]))) bad = true;
            if ((u & 0x0E000090u) == 0x00000090u && (u & 0x60u) && in[un]) bad = true;  // (read through: GU's code)
            int wr = arm_reg_written(u);
            if (wr >= 0) in[wr] = false;
            bool any = false;
            for (int r = 0; r < 16; r++) any |= in[r];
            if (!any) break;
        }
        if (bad || !added || !cmps || base < 0) continue;
        // (one twin for all the offsets compared: the same range)
        uint32_t real = real_code(v + (uint32_t)seen[0]) - (uint32_t)seen[0];
        bool same = real_code(v + (uint32_t)seen[0]) != 0;
        for (int k = 1; k < cmps; k++) same &= real_code(v + (uint32_t)seen[k]) - (uint32_t)seen[k] == real;
        if (!same) continue;
        uint32_t nv = real - GU_SHADOW;
        ST32(a, (w & 0xFFF0F000u) | ((nv & 0xF000u) << 4) | (nv & 0xFFFu));
        ST32(b, (t & 0xFFF0F000u) | ((nv >> 28) << 16) | ((nv >> 16) & 0xFFFu));
        bases[base] = a;
        for (int k = 0; k < cmps && ncmp_fixed < 256; k++) cmp_fixed[ncmp_fixed++] = seen_at[k];
        LOG("[forge] %s+%x: GU code main+%x compared as a pointer: MHXX's main+%x\n", name, a - text, v, real - MAIN_BASE);
        n++;
    }
    // the second form: two adds of immediates to a main seen above (within 0x400 bytes), then compared
    for (uint32_t a = text; a + 12 <= text + size; a += 4) {
        uint32_t u1 = LD32(a), u2 = LD32(a + 4);
        if ((u1 & 0x0FE00000u) != 0x02800000u || (u1 >> 28) != 0xE) continue;
        uint32_t ra = (u1 >> 12) & 15, rb = (u1 >> 16) & 15;
        if (!bases[rb] || a - bases[rb] > 0x400 || ra == 15 || rb == 15) continue;
        if ((u2 & 0x0FE00000u) != 0x02800000u || ((u2 >> 16) & 15) != ra || ((u2 >> 12) & 15) != ra || (u2 >> 28) != 0xE) continue;
        uint32_t k = arm_imm(u1) + arm_imm(u2), real = k < g_modules[0].text_size ? real_code(k) : 0;
        if (!real) continue;
        bool compared = false;
        for (uint32_t c = a + 8; c < a + 24 && c + 4 <= text + size; c += 4) {
            uint32_t u = LD32(c);
            if ((u & 0x0FF0F010u) == 0x01500000u && !(u & 0xFF0u) && (((u >> 16) & 15) == ra || (u & 15) == ra)) {
                compared = true;
                if (ncmp_fixed < 256) cmp_fixed[ncmp_fixed++] = c;
                break;
            }
            if (arm_reg_written(u) == (int)ra || ((u >> 16) & 15) == ra || (u & 15) == ra) break;
        }
        if (!compared) continue;
        ST32(a, 0xE3000000u | (ra << 12) | ((real & 0xF000u) << 4) | (real & 0xFFFu));         // movw ra, #lo
        ST32(a + 4, 0xE3400000u | (ra << 12) | ((real >> 28) << 16) | ((real >> 16) & 0xFFFu));  // movt ra, #hi
        LOG("[forge] %s+%x: GU code main+%x compared as a pointer: MHXX's main+%x\n", name, a - text, k, real - MAIN_BASE);
        n++;
    }
    return n;
}

// ---- a range of GU's data a plugin checks a pointer against ("is this vtable one of the game's?", MHGU Wishlist's
// visible(): vt >= base + 0x1400000 && vt < base + 0x1830000). The game's pointers are MHXX's real ones and base is
// the region, so it never held. The compiler moves the two bounds about (kept in registers, on the stack, the base
// reloaded), so they are found by their shape near each other: the lower one add rx, rb, #lo, the upper one two adds
// (add ry, rb, #h1; add rz, ry, #h2: the value can't be one immediate), within 0x100 bytes. Each becomes the bound
// that, added to the region's base, gives MHXX's address of the same data (rounded outwards to a value an add can
// hold; the upper's second add adds 0). (A single add of 0x1400000 alone is GU's code size: KatSmithy's "a pointer
// into the code" check, which the region already answers.)
static uint32_t arm_round(uint32_t v, bool up, uint32_t *enc) {  // the nearest value at or below (above) v an add can hold
    uint32_t best = up ? 0xFFFFFFFFu : 0, be = 0;
    for (uint32_t r = 0; r < 16; r++)
        for (uint32_t k = 0; k < 256; k++) {
            uint32_t x = r ? (k >> (2 * r)) | (k << (32 - 2 * r)) : k;
            if (up ? (x >= v && x <= best) : (x <= v && x >= best)) best = x, be = r << 8 | k;
        }
    *enc = be;
    return best;
}
static uint32_t data_xx_lo(uint32_t lo, uint32_t hi) {  // MHXX's lowest address of GU's data in [lo, hi), 0: none
    uint32_t best = 0;
    for (uint32_t i = 0; i < sizeof GU2XX_GLOBAL / sizeof GU2XX_GLOBAL[0]; i++) {
        uint32_t g = GU2XX_GLOBAL[i].gu, l = GU2XX_GLOBAL[i].last;
        if (l < lo || g >= hi) continue;
        uint32_t x = GU2XX_GLOBAL[i].xx + (g < lo ? lo - g : 0);
        if (!best || x < best) best = x;
    }
    return best;
}
static uint32_t data_xx_hi(uint32_t lo, uint32_t hi) {  // MHXX's address past its highest of GU's data in [lo, hi)
    uint32_t best = 0;
    for (uint32_t i = 0; i < sizeof GU2XX_GLOBAL / sizeof GU2XX_GLOBAL[0]; i++) {
        uint32_t g = GU2XX_GLOBAL[i].gu, l = GU2XX_GLOBAL[i].last + 0x40;
        if (l < lo || g >= hi) continue;
        uint32_t x = GU2XX_GLOBAL[i].xx + ((l < hi ? l : hi - 1) - g) + 1;
        if (x > best) best = x;
    }
    return best;
}
#define GU_DATA_START 0x013f0000u  // (GU's code ends here: a bound below it is not one of data)
#define GU_DATA_END   0x01900000u
static bool add_imm(uint32_t u) { return (u & 0xFFF00000u) == 0xE2800000u && ((u >> 12) & 15) != 15 && ((u >> 16) & 15) != 15; }
static uint32_t upper_at(uint32_t a, uint32_t end, uint32_t *second) {  // the two adds of an upper bound at a: their sum (0: not one), the second's address
    uint32_t u1 = LD32(a);
    if (!add_imm(u1)) return 0;
    uint32_t ry = (u1 >> 12) & 15;
    for (uint32_t c = a + 4; c < a + 28 && c + 4 <= end; c += 4) {  // (the second may come a few instructions later)
        uint32_t u2 = LD32(c);
        if (add_imm(u2) && ((u2 >> 16) & 15) == ry) {
            uint32_t t = arm_imm(u1) + arm_imm(u2);
            *second = c;
            return arm_imm(u1) && arm_imm(u2) && t > GU_DATA_START && t <= GU_DATA_END ? t : 0;
        }
        if (arm_reg_written(u2) == (int)ry || ((u2 >> 16) & 15) == ry || (u2 & 15) == ry) return 0;
    }
    return 0;
}
static int fix_data_ranges(const char *name, uint32_t text, uint32_t size) {
    // (all the bounds found first: two lowers may share an upper, which is changed once)
    enum { MAXB = 256 };
    uint32_t up_at[MAXB], up_second[MAXB], up_v[MAXB], lo_at[MAXB], nup = 0, nlo = 0, end = text + size;
    for (uint32_t a = text; a + 4 <= end; a += 4) {
        uint32_t u = LD32(a), s2, t;
        if (!add_imm(u)) continue;
        // (an upper's second add is not a lower)
        bool second = false;
        for (uint32_t k = 0; k < nup; k++) second |= up_second[k] == a;
        if (arm_imm(u) >= GU_DATA_START && arm_imm(u) < GU_DATA_END && !second) {
            if (nlo < MAXB) lo_at[nlo++] = a;
        } else if (!second && (t = upper_at(a, end, &s2)) && nup < MAXB) up_at[nup] = a, up_second[nup] = s2, up_v[nup++] = t;
    }
    bool up_done[MAXB] = {0};
    int n = 0;
    for (uint32_t i = 0; i < nlo; i++) {
        uint32_t a = lo_at[i], lo = arm_imm(LD32(a)), best = MAXB;
        for (uint32_t k = 0; k < nup; k++)  // the nearest upper above lo within 0x100 bytes
            if (up_v[k] > lo && (up_at[k] > a ? up_at[k] - a : a - up_at[k]) <= 0x100 &&
                (best == MAXB || (up_at[k] > a ? up_at[k] - a : a - up_at[k]) < (up_at[best] > a ? up_at[best] - a : a - up_at[best])))
                best = k;
        if (best == MAXB) continue;
        uint32_t hi = up_v[best], xlo = data_xx_lo(lo, hi), xhi = data_xx_hi(lo, hi), e1, e2;
        if (!xlo || !xhi) continue;
        uint32_t nl = arm_round(MAIN_BASE + xlo - GU_SHADOW, false, &e1), nh = arm_round(MAIN_BASE + xhi - GU_SHADOW, true, &e2);
        if (nl >= nh) continue;
        ST32(a, (LD32(a) & 0xFFFFF000u) | e1);
        if (!up_done[best]) {
            ST32(up_at[best], (LD32(up_at[best]) & 0xFFFFF000u) | e2);
            ST32(up_second[best], LD32(up_second[best]) & 0xFFFFF000u);  // (add rz, ry, #0)
            up_done[best] = true;
        }
        LOG("[forge] %s+%x: a pointer checked against GU's data main+%x..%x: MHXX's main+%x..%x\n", name, a - text, lo,
            hi, nl + GU_SHADOW - MAIN_BASE, nh + GU_SHADOW - MAIN_BASE);
        n++;
    }
    return n;
}

// rd's value is compared with what another register holds, and that one was made by a subtraction just before:
// rd(owner) - base == VTABLE (MHGU Wishlist's lobby and quest menus). Then rd is an offset into GU's data like any
// other, not a word read from GU's code. cmp at c, rd's pair starting at a
static bool compared_with_difference(uint32_t c, uint32_t a, uint32_t rd, uint32_t text) {
    uint32_t u = LD32(c), rn = (u >> 16) & 15, rm = u & 15, other = rn == rd ? rm : rn;
    if (other == rd) return false;
    for (uint32_t p = c; p > text && p + 28 >= a;) {
        uint32_t s = LD32(p -= 4);
        if (arm_reg_written(s) != (int)other) continue;
        return (s & 0xFFE00010u) == 0xE0400000u;  // sub rd, rn, rm (always, no s, no register shift)
    }
    return false;
}

// A value made from rd's with orr, which in GU only added (ITEM_BOX | 0x80: MHGU Wishlist's pouch): MHXX's offset may
// have those bits set already. The orr becomes an add. After rd's pair at b, the old value v and the new nv
static int orr_to_add(const char *name, uint32_t b, uint32_t end, uint32_t rd, uint32_t v, uint32_t nv, uint32_t text) {
    for (uint32_t c = b + 4; c < b + 24 && c + 4 <= end; c += 4) {
        uint32_t u = LD32(c);
        if ((u & 0xFFF00000u) == 0xE3800000u && ((u >> 16) & 15) == rd) {  // orr rx, rd, #imm
            uint32_t i = arm_imm(u);
            if (v & i || !(nv & i)) return 0;
            ST32(c, u ^ 0x01000000u);  // (orr -> add)
            LOG("[forge] %s+%x: MHGU data main+%x | %#x: an add\n", name, c - text, v, i);
            return 1;
        }
        if (arm_reg_written(u) == (int)rd) return 0;
    }
    return 0;
}

// A vtable slot of GU's read through base + offset and then compared, where what it is compared with stays the
// plugin's base + a GU code offset (that register also names GU's code the plugin reads or hooks, so fix_code_pointers
// could not change it): MHGU Wishlist's menu check, rd(base + QUEST_VTABLE + 0x24) == base + 0x66ed24. The read is
// left on the region, which shows that slot pointing at GU's twin in the region (slot_show), so the sum matches.
//   movw / movt rd, #slot; ldr rx, [rbase, rd]  (or add ra, rbase, rd; ldr rx, [ra, #f]);  ...; cmp rx, ry
static bool region_slot(const char *name, uint32_t b, uint32_t rd, uint32_t v, uint32_t end, uint32_t text) {
    uint32_t ra = 16, ld = 0, rx = 16, field = 0;
    for (uint32_t c = b + 4; c < b + 28 && c + 4 <= end && !ld; c += 4) {
        uint32_t u = LD32(c);
        if ((u >> 28) != 0xE) return false;
        if (ra == 16 && (u & 0x0FF00FF0u) == 0x07900000u && ((u & 15) == rd || ((u >> 16) & 15) == rd))
            ld = c, rx = (u >> 12) & 15;  // ldr rx, [rn, rm]
        else if (ra == 16 && (u & 0x0FE00FF0u) == 0x00800000u && ((u & 15) == rd || ((u >> 16) & 15) == rd))
            ra = (u >> 12) & 15;  // add ra, rn, rm
        else if (ra != 16 && (u & 0x0F700000u) == 0x05100000u && ((u >> 16) & 15) == ra && (u & 0x00800000u))
            ld = c, rx = (u >> 12) & 15, field = u & 0xFFF;  // ldr rx, [ra, #f]
        else if (arm_reg_written(u) == (int)rd || (ra != 16 && arm_reg_written(u) == (int)ra)) return false;
    }
    if (!ld || rx == 15) return false;
    if (ra != 16)  // (ra used for this read only: the region shows no other word of the vtable)
        for (uint32_t c = ld + 4; c < ld + 32 && c + 4 <= end; c += 4) {
            uint32_t u = LD32(c);
            if (arm_reg_written(u) == (int)ra) break;
            if ((u & 0x0C000000u) == 0x04000000u && ((u >> 16) & 15) == ra) return false;
        }
    uint32_t cmp_at = 0;
    for (uint32_t c = ld + 4; c < ld + 48 && c + 4 <= end; c += 4) {
        uint32_t u = LD32(c);
        if ((u & 0x0E000000u) == 0x0A000000u || (u & 0x0FFFFFF0u) == 0x012FFF10u) break;
        if ((u & 0x0FF0F010u) == 0x01500000u && !(u & 0xFF0u) && (((u >> 16) & 15) == rx || (u & 15) == rx)) { cmp_at = c; break; }
        if (arm_reg_written(u) == (int)rx) break;
    }
    if (!cmp_at || cmp_was_fixed(cmp_at)) return false;
    uint32_t gu = v + field, xx = global_xx(gu), w = xx ? LD32(MAIN_BASE + xx) : 0;
    if (!xx || w - MAIN_BASE >= g_modules[0].text_size) return false;  // (MHXX's slot holds a pointer to its code)
    bool known = false;
    for (uint32_t i = 0; i < nslots; i++) known |= slots[i] == gu;
    if (!known && nslots < NSLOTS) slots[nslots++] = gu;
    if (state > 0) slot_show(gu);
    LOG("[forge] %s+%x: GU's vtable slot main+%x read from the region and compared: the region shows it as GU's\n", name,
        ld - text, gu);
    return true;
}

int gucompat_fix_plugin(const char *name, uint32_t text, uint32_t size) {
    ncmp_fixed = 0;
    int n = fix_code_pointers(name, text, size);  // (first: region_slot leaves the slots of the compares it changed)
    for (uint32_t a = text; a + 8 <= text + size; a += 4) {
        uint32_t w = LD32(a);
        // movw rd, #lo, under any condition: the IAI mod keeps 8 of its constants in conditional pairs (movwne /
        // movtne: sGameControl, the second vtable it accepts for its kind-1 file), which, left as GU's, kept its
        // resource patch from ever starting
        if ((w & 0x0FF00000u) != 0x03000000u || (w >> 28) == 0xF) continue;
        uint32_t rd = (w >> 12) & 15, cond = w >> 28;
        for (uint32_t b = a + 4; b < a + 20 && b + 4 <= text + size; b += 4) {
            uint32_t t = LD32(b);
            if (((t >> 12) & 15) != rd || (t >> 28) != cond) continue;
            if ((t & 0x0FF00000u) != 0x03400000u) break;  // (another write of rd first: not a pair)
            uint32_t v = (((t >> 4) & 0xF000u) | (t & 0xFFFu)) << 16 | ((w >> 4) & 0xF000u) | (w & 0xFFFu);
            // (a value the plugin compares with what it read from the game's code: a word as GU has it, which the
            // region shows as GU has it, not an address)
            bool compared = false;
            uint32_t cmp_at = 0;
            for (uint32_t c = b + 4; c < b + 28 && c + 4 <= text + size; c += 4) {
                uint32_t u = LD32(c);
                bool reads = ((u >> 16) & 15) == rd || (u & 15) == rd;
                if ((u & 0x0FF0F000u) == 0x01500000u && reads) { compared = true, cmp_at = c; break; }  // cmp rn, rm
                if (reads || ((u >> 12) & 15) == rd) break;
            }
            uint32_t xx = v >= g_modules[0].text_size && !shown_data(v) ? global_xx(v) : 0;
            if (compared && !(xx && compared_with_difference(cmp_at, a, rd, text))) break;
            if (compared)
                LOG("[forge] %s+%x: MHGU data main+%x compared with a pointer less the base\n", name, a - text, v);
            else if (xx && region_slot(name, b, rd, v, text + size, text)) break;
            // (the base of a field read right after: add ra, rd, base; ldr rb, [ra, #imm]. GU's word at v + imm is
            // what the plugin reads, and MHXX may keep it elsewhere than xx + imm: FasterFieldHunter reads the import
            // slot 0x1bc past one it names, and MHXX's import slots are laid out otherwise)
            int32_t field = 0;
            for (uint32_t c = b + 4, ra = 16; xx && c < b + 40 && c + 4 <= text + size; c += 4) {
                uint32_t u = LD32(c);
                if ((u >> 28) != 0xE) continue;
                if (ra == 16 && (u & 0x0FE00FF0u) == 0x00800000u && (((u >> 16) & 15) == rd || (u & 15) == rd)) {
                    ra = (u >> 12) & 15;  // add ra, rn, rm
                    continue;
                }
                if (ra != 16 && (u & 0x0F500000u) == 0x05100000u && ((u >> 16) & 15) == ra) {  // ldr rb, [ra, #imm]
                    field = (int32_t)(u & 0xFFFu) * ((u & 0x00800000u) ? 1 : -1);
                    break;
                }
                if (ra != 16 && ((u >> 12) & 15) == ra) break;
            }
            if (field) {
                uint32_t at = global_xx(v + (uint32_t)field);
                if (at && at != xx + (uint32_t)field) {
                    LOG("[forge] %s+%x: the word %+d past MHGU data main+%x is at MHXX's main+%x\n", name, a - text,
                        field, v, at);
                    xx = at - (uint32_t)field;
                }
            }
            if (xx) {
                uint32_t nv = MAIN_BASE + xx - GU_SHADOW;
                ST32(a, (w & 0xFFF0F000u) | ((nv & 0xF000u) << 4) | (nv & 0xFFFu));
                ST32(b, (t & 0xFFF0F000u) | ((nv >> 28) << 16) | ((nv >> 16) & 0xFFFu));
                LOG("[forge] %s+%x: MHGU data main+%x is MHXX's main+%x\n", name, a - text, v, xx);
                n++;
                if (!compared) n += orr_to_add(name, b, text + size, rd, v, nv, text);
            }
            break;
        }
    }
    return n + fix_data_ranges(name, text, size);
}

// A plugin's checks of GU's code, before its forge_onLoad: records of a GU code offset and the 32 bytes the plugin
// expects there (Key Quest Markers, World Sharpness Gauge, and the like keep them in their read-only data). One that
// nearly matches what the region shows (4 to 7 of 8 words) is logged with the words that differ: why a plugin says
// "code mismatch".
void gucompat_check_signatures(const char *plugin, uint32_t ro, uint32_t len) {
    if (state <= 0) return;
    int logged = 0, checked = 0;
    for (uint32_t a = ro; a + 36 <= ro + len && logged < 12; a += 4) {
        uint32_t off = LD32(a);
        if (off < 0x10000 || off >= 0x13f2000 || (off & 3) || off + 32 > GU_SHADOW_SIZE) continue;
        int same = 0;
        for (int k = 0; k < 8; k++) same += LD32(a + 4 + 4 * k) == LD32(GU_SHADOW + off + 4 * k);
        if (same == 8) { checked++; continue; }
        // (only code this port maps and words that read as ARM code: a plugin's other tables only look like this)
        if (same < 4 || !range_of_gu(off) || (LD32(a + 4) >> 28) != 0xE) continue;
        char diff[200];
        int n = 0;
        for (int k = 0; k < 8 && n < (int)sizeof diff - 40; k++) {
            uint32_t want = LD32(a + 4 + 4 * k), shown = LD32(GU_SHADOW + off + 4 * k);
            if (want != shown) n += snprintf(diff + n, sizeof diff - n, " +%d %08x/%08x", 4 * k, want, shown);
        }
        const Range *r = range_of_gu(off);
        LOG("[forge] %s expects GU's code at main+%x (MHXX main+%x): %d of 8 words differ (wanted/shown):%s\n", plugin,
            off, r ? r->xx + (off - r->gu) : 0, 8 - same, diff);
        logged++;
    }
    if (checked || logged) LOG("[forge] %s: %d checks of GU's code match, %d differ (above)\n", plugin, checked, logged);
}

// ---- GU's exefs patches (runtime/mods.c: a mod's .ips / .pchtxt for GU 1.4.0's main) ----------------------------
// A patch of GU's main at image offset gu, len bytes, as one of MHXX's: where it goes (*xx) and its bytes (out, len
// bytes). Code: the range it is in, as runtime/game/gu2xx.h has it, and in its words a B / BL to GU's code goes to
// MHXX's twin, and a movw / movt pair that names GU's data or code (main + offset, or an offset an `add r, pc, r`
// right after makes relative to the pc) names MHXX's. Data: where GU's is in MHXX, and a word there that MHXX's slot
// holds a pointer in names MHXX's data or code. 0, and why, when a part of it has no twin in MHXX.
static uint32_t movw_imm(uint32_t w) { return (w >> 4 & 0xF000u) | (w & 0xFFFu); }
static uint32_t movw_set(uint32_t w, uint32_t v) { return (w & 0xFFF0F000u) | (v & 0xF000u) << 4 | (v & 0xFFFu); }
// A mod's new code past GU's (Atmosphere cheats write theirs into the padding after GU's last function: 4U Charge
// Blade at main+13f1e10): somewhere of its own in MHXX, as close to main as a jump reaches either way. The gap below
// main first, the one between main and sdk if that is taken; interpreted (interp_add_range), as new code is.
#define GU_CAVE      0x013EF000u  // (GU's code ends at main+13efd58)
#define GU_CAVE_SIZE 0x00080000u
static uint32_t cave;  // its address in MHXX, 0: not set up (or nowhere free)
static bool cave_ready(void) {
    static bool tried;
    if (tried) return cave != 0;
    tried = true;
    static const uint32_t at[] = {0x00180000u, 0x02370000u};
    for (unsigned i = 0; i < sizeof at / sizeof at[0] && !cave; i++) {
        if (kernel_mapped(at[i], 1) || kernel_mapped(at[i] + GU_CAVE_SIZE - 1, 1)) continue;
        plat_commit(GUEST_BASE + at[i], GU_CAVE_SIZE);
        kernel_map_region(at[i], GU_CAVE_SIZE, 3, 7);
        interp_add_range(at[i], at[i] + GU_CAVE_SIZE);
        cave = at[i];
        LOG("[forge] new code past MHGU's (main+%x..%x) goes to %08x in MHXX\n", GU_CAVE, GU_CAVE + GU_CAVE_SIZE, cave);
    }
    if (!cave) LOG("[forge] no room for new code past MHGU's: mods that put code there can't be translated\n");
    return cave != 0;
}
static bool in_cave(uint32_t gu) { return gu - GU_CAVE < GU_CAVE_SIZE && !range_of_gu(gu); }
static uint32_t gu_twin(uint32_t gu) {  // MHXX's offset of GU's code or data at offset gu (or of new code), 0: none
    const Range *r = range_of_gu(gu);
    if (r) return r->xx + (gu - r->gu);
    if (in_cave(gu)) return cave_ready() ? cave - MAIN_BASE + (gu - GU_CAVE) : 0;  // (below main: wraps, as addresses do)
    return global_xx(gu);
}
uint32_t gucompat_twin(uint32_t gu) { return gu_twin(gu); }
static bool is_code_twin(uint32_t gu) { return range_of_gu(gu) || in_cave(gu); }
int gucompat_translate_patch(uint32_t gu, const uint8_t *in, uint32_t len, uint32_t *xx, uint8_t *out, char *why,
                             size_t whyn) {
    memcpy(out, in, len);
    const Range *r = range_of_gu(gu);
    if (r || in_cave(gu)) {  // ---- code (or new code past GU's)
        if (r && gu + len - r->gu > r->len) { snprintf(why, whyn, "crosses the end of a stretch of GU's code MHXX shares"); return 0; }
        if (!r && !in_cave(gu + len - 1)) { snprintf(why, whyn, "new code at GU main+%x runs past the room for it", gu); return 0; }
        if (!(*xx = gu_twin(gu))) { snprintf(why, whyn, "no room for new code past GU's"); return 0; }
        if ((gu | len) & 3) return 1;  // (not whole instructions: the bytes as they are)
        uint32_t n = len / 4;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t w, p = gu + 4 * i, q = *xx + 4 * i;
            memcpy(&w, out + 4 * i, 4);
            if ((w >> 28) != 0xF && (w & 0x0E000000u) == 0x0A000000u) {  // B / BL
                uint32_t t = p + 8 + (uint32_t)((int32_t)(w << 8) >> 6), tx = is_code_twin(t) ? gu_twin(t) : 0;
                if (!tx) { snprintf(why, whyn, "a jump at GU main+%x to main+%x: no twin in MHXX", p, t); return 0; }
                int32_t d = (int32_t)(tx - (q + 8));
                if (d < -0x2000000 || d >= 0x2000000) { snprintf(why, whyn, "a jump at GU main+%x: too far in MHXX", p); return 0; }
                w = (w & 0xFF000000u) | ((uint32_t)d >> 2 & 0xFFFFFFu);
                memcpy(out + 4 * i, &w, 4);
            } else if ((w & 0x0FF00000u) == 0x03000000u) {  // movw rd: with its movt, a value to look at
                uint32_t rd = w >> 12 & 15, j = i + 1, t = 0;
                for (; j < n && j < i + 4; j++) {
                    memcpy(&t, out + 4 * j, 4);
                    if ((t & 0x0FF00000u) == 0x03400000u && (t >> 12 & 15) == rd) break;
                }
                if (j >= n || j >= i + 4) continue;
                uint32_t v = movw_imm(t) << 16 | movw_imm(w), nv = 0;
                uint32_t a, u = 0;  // an add rd, pc, rd (or rd, rd, pc) right after: an offset from that pc
                for (a = j + 1; a < j + 3; a++) {  // (past the patch: the game's code there, MHXX's twin of GU's)
                    if (a < n) memcpy(&u, out + 4 * a, 4);
                    else u = *xx + 4 * a + 4 <= g_modules[0].text_off + g_modules[0].text_size ? LD32(MAIN_BASE + *xx + 4 * a) : 0;
                    if ((u & 0x0FFF0FF0u) == 0x008F0000u && (u & 15) == rd && (u >> 12 & 15) == rd) break;
                    if ((u & 0x0FF00FFFu) == 0x0080000Fu && (u >> 16 & 15) == rd && (u >> 12 & 15) == rd) break;
                }
                if (a < j + 3) {
                    uint32_t target = gu + 4 * a + 8 + v, tx = gu_twin(target);
                    if (!tx) { snprintf(why, whyn, "an address at GU main+%x (main+%x) has no twin in MHXX", p, target); return 0; }
                    nv = tx - (*xx + 4 * a + 8);
                } else if (v - MAIN_BASE < 0x02000000u && gu_twin(v - MAIN_BASE)) {
                    nv = MAIN_BASE + gu_twin(v - MAIN_BASE);
                } else {
                    continue;  // (a number)
                }
                w = movw_set(w, nv & 0xFFFF), t = movw_set(t, nv >> 16);
                memcpy(out + 4 * i, &w, 4), memcpy(out + 4 * j, &t, 4);
            }
        }
        return 1;
    }
    uint32_t x = global_xx(gu);  // ---- data
    if (!x || (len > 1 && global_xx(gu + len - 1) != x + len - 1)) {
        snprintf(why, whyn, "GU main+%x: %s", gu, gu < GU_DATA_START ? "GU code MHXX doesn't share" : "data with no twin in MHXX");
        return 0;
    }
    *xx = x;
    if ((gu | len) & 3) return 1;
    for (uint32_t k = 0; k < len; k += 4) {
        uint32_t w, tw;
        memcpy(&w, out + k, 4);
        if (w - MAIN_BASE < 0x02000000u && (tw = gu_twin(w - MAIN_BASE))) {
            w = MAIN_BASE + tw;  // (main + GU's offset, as mods write their pointers: MHXX's)
        } else if (w && loader_relative_slot(&g_modules[0], x + k) && (tw = gu_twin(w))) {
            w = tw;  // (an offset in a word the loader relocates: a pointer, to MHXX's)
        } else {
            continue;
        }
        memcpy(out + k, &w, 4);
    }
    return 1;
}
