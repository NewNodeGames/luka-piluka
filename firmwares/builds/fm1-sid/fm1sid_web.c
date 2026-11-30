/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 SID (joakimeriksson/fm1-sid) in the browser, for Luka: its fm1-dock module (dock/fm1sid_module.c, the whole
 * firmware: the tune player, the GoatTracker editor, the synth, reSID and its own SID model) on a host made here, in
 * place of fm1-dock's (firmware/dock/hb_module.h's hb_host_t). FM-1 SID publishes no browser build: its own page
 * emulates the whole FM-1. This is Luka's, built by builds/fm1-sid/build.sh; nothing of fm1-sid is changed.
 *
 * It gives the page fm1-base's web interface (base/web/emu/emu_web.c, the "x0x" family in Luka's
 * ui/web/native-worklet.js), so Luka plays it as it plays those: web_render pulls sound, web_fb is the screen (RGB565
 * high byte first, as the panel takes it), buttons and keys as masks, buttons by label (FX .. REC, then OCT-, OCT+),
 * encoders by role (SELECT, ALGORITHM, PRESETS, KNOB 1..4), MASTER 0..4096, MIDI in as USB-MIDI packets, the lights
 * as masks, and what it saves as objects the page keeps: the settings record, then the banks its songs are kept in.
 *
 * The device's time is the sound's: ms() moves on with the frames rendered, and the module's main loop (draw) runs
 * every DRAW_MS of it, as fm1-dock's main loop runs it between its audio interrupts. */
#include <stdint.h>

#define HB_DESC const hb_module_t hb_module    /* (fm1-dock puts it in a section of the module's image: here, a variable) */
#include "fm1sid_module.c"                     /* fm1-sid's dock/ (-I): firmware/fm1sid.c on dock/dock_platform.h */

#define EXPORT __attribute__((used, visibility("default")))
#define DRAW_MS 10u
#define NKEYS 27u

/* ---------------------------------------------------------------------------------------- the device's time --- */
static uint32_t w_now_ms, w_frac;                  /* frac: frames toward the next millisecond, x 1000 */
/* The app waits a few ms in places for the audio interrupt to finish its block (fm1_delay_ms: dock_platform.h spins on
 * ms()). Here the sound is never made while the app runs, so there is nothing to wait for, and the time would never
 * move on: asked SPIN times in a row with no sound made between, it moves on a millisecond, as the wait would have
 * taken. (The app's own reads of the time are a few a pass: far fewer.) */
#define SPIN 4096u
static uint32_t w_spins;
static uint32_t h_ms(void)
{
    if (++w_spins >= SPIN) {
        w_spins = 0;
        w_now_ms++;
    }
    return w_now_ms;
}
static uint32_t h_ticks(void) { return w_now_ms * 24000u + w_frac * 24u / 44u; }

/* ------------------------------------------------------------------------------------------------ the screen ----- */
static uint16_t w_screen[240 * 240];                 /* RGB565 high byte first (the panel's order): as blit() gets it */
static uint32_t w_blits;
static void h_blit(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *px)
{
    int32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i >= 0 && x + i < 240 && y + j >= 0 && y + j < 240)
                w_screen[(y + j) * 240 + x + i] = px[j * w + i];
    w_blits++;
}
static void h_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    uint16_t v = (uint16_t)(c >> 8 | c << 8);
    for (j = y < 0 ? 0 : y; j < y + h && j < 240; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < 240; i++)
            w_screen[j * 240 + i] = v;
    w_blits++;
}

/* ------------------------------------------------------------------------------------------------ the lights --- */
static uint32_t w_lit_btn, w_dim_btn, w_lit_keys, w_dim_keys;   /* buttons by label bit, keys by key */
static uint32_t w_label_of(uint32_t id) { return id >= 2u ? id - 2u : 12u + id; }   /* fm1-dock's id -> label bit */
static void h_led(uint32_t id, uint32_t on)
{
    uint32_t *lit, *dim, bit;
    if (id >= 14u + NKEYS)
        return;                                /* (an SMK-37's own buttons: none here) */
    if (id >= 14u) { lit = &w_lit_keys; dim = &w_dim_keys; bit = 1u << (id - 14u); }
    else { lit = &w_lit_btn; dim = &w_dim_btn; bit = 1u << w_label_of(id); }
    *lit = on == 1u ? *lit | bit : *lit & ~bit;
    *dim = on == 2u ? *dim | bit : *dim & ~bit;
}

/* ------------------------------------------------------------------------------- what it keeps: the objects --- */
/* object 0: its settings record; object b (1..NBANK): bank b. 16 song slots of 3 banks (firmware/store.c) */
#define SET_MAX 240u
#define NBANK (16u * 3u)
#define NOBJ (1u + NBANK)
static uint8_t w_store[NOBJ][HB_BANK_MAX];
static int32_t w_store_len[NOBJ];
static uint32_t w_store_writes, w_store_init;
static void w_store_ready(void)
{
    uint32_t o;
    if (w_store_init)
        return;
    w_store_init = 1;
    for (o = 0; o < NOBJ; o++)
        w_store_len[o] = -1;
}
static void w_copy(uint8_t *d, const uint8_t *s, uint32_t n) { while (n--) *d++ = *s++; }
static int h_load(void *p, uint32_t n)
{
    w_store_ready();
    if (w_store_len[0] < 0 || (uint32_t)w_store_len[0] != n)
        return -1;
    w_copy(p, w_store[0], n);
    return 0;
}
static void h_save(const void *p, uint32_t n)
{
    w_store_ready();
    if (n > SET_MAX)
        return;
    w_copy(w_store[0], p, n);
    w_store_len[0] = (int32_t)n;
    w_store_writes++;
}
static int h_bank_load_n(uint32_t idx, void *p, uint32_t n)
{
    int32_t len;
    w_store_ready();
    if (idx < 1u || idx > NBANK || (len = w_store_len[idx]) < 0)
        return -1;
    if (n && p)
        w_copy(p, w_store[idx], (uint32_t)len < n ? (uint32_t)len : n);
    return len;
}
static int h_bank_save_n(uint32_t idx, const void *p, uint32_t n)
{
    w_store_ready();
    if (idx < 1u || idx > NBANK || n > HB_BANK_MAX)
        return -1;
    if (n)
        w_copy(w_store[idx], p, n);
    w_store_len[idx] = n ? (int32_t)n : -1;
    w_store_writes++;
    return 0;
}
static uint32_t h_bank_free(void)
{
    uint32_t b, k = 0;
    w_store_ready();
    for (b = 1; b <= NBANK; b++)
        k += w_store_len[b] < 0;
    return k;
}
static int h_bank_load(void *p, uint32_t n) { return h_bank_load_n(1, p, n) < 0 ? -1 : 0; }
static int h_bank_save(const void *p, uint32_t n) { return h_bank_save_n(1, p, n); }

/* ---------------------------------------------------------------------------------------------- the rest --- */
static uint32_t w_master = 3200;                 /* Q12, from the page's MASTER (web_master) */
static uint32_t h_master(void) { return w_master; }
static uint32_t w_seed = 0x2545F491u;
static uint32_t h_rand(void) { w_seed ^= w_seed << 13; w_seed ^= w_seed >> 17; w_seed ^= w_seed << 5; return w_seed; }
static void h_log(const char *s) { (void)s; }
static void h_log_u32(const char *s, uint32_t v) { (void)s; (void)v; }
static void h_midi_send(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }   /* (nowhere to go) */
static void h_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t c)
{ (void)x; (void)y; (void)w; (void)big; (void)s; (void)fg; (void)c; }   /* (FM-1 SID draws its own: HB_F_SCREEN) */
static int32_t h_text_w(uint32_t big, const char *s) { (void)big; (void)s; return 0; }
static void h_cv_begin(int32_t w, int32_t h, uint16_t bg) { (void)w; (void)h; (void)bg; }
static void h_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
static void h_cv_line(int32_t a, int32_t b, int32_t c, int32_t d, uint16_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
static void h_cv_pixel(int32_t x, int32_t y, uint16_t c) { (void)x; (void)y; (void)c; }
static void h_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t fg) { (void)x; (void)y; (void)big; (void)s; (void)fg; }
static void h_cv_blit(int32_t x, int32_t y) { (void)x; (void)y; }
static uint32_t h_sense_keys(void) { return 0; }   /* (no key force here) */
static int h_key_sense(uint32_t k, hb_key_sense_t *o) { (void)k; (void)o; return -1; }
static void h_sense_set(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { (void)a; (void)b; (void)c; (void)d; }
static int h_c1_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }   /* (no second core: it does the work) */
static int h_c1_wait(void) { return 0; }
static void h_key_base(uint32_t n) { (void)n; }
static const void *h_pack_find(const char *name, uint32_t *size) { (void)name; if (size) *size = 0; return 0; }

static const hb_host_t w_host = {
    HB_ABI, sizeof(hb_host_t), h_ms, h_ticks, h_log, h_log_u32, h_fill, h_text,
    h_cv_begin, h_cv_rect, h_cv_line, h_cv_pixel, h_cv_text, h_cv_blit, h_led, h_rand, h_load, h_save, h_midi_send,
    h_master, h_blit, h_text_w, h_bank_load, h_bank_save, h_sense_keys, h_key_sense, h_sense_set,
    h_bank_load_n, h_bank_save_n, h_bank_free, h_c1_run, h_c1_wait, HB_BOARD_FM1, h_key_base, h_pack_find,
};

/* ------------------------------------------------------------------------------------------ the page's side --- */
static uint32_t w_booted, w_held_btn, w_held_keys, w_last_draw;
static int32_t w_blk[2 * 1024];
static float w_out_l[1024], w_out_r[1024];

EXPORT void web_boot(void)
{
    w_store_ready();
    if (hb_module.init(&w_host) == 0)
        w_booted = 1;
    hb_module.draw(1);
    w_last_draw = w_now_ms;
}

EXPORT float *web_out_l(void) { return w_out_l; }
EXPORT float *web_out_r(void) { return w_out_r; }
/* n frames (<= 1024): the audio interrupt's render, then the main loop when its time has come */
EXPORT void web_render(uint32_t n)
{
    uint32_t k;
    float g;
    if (n > 1024u)
        n = 1024u;
    w_spins = 0;
    for (k = 0; k < 2u * n; k++)
        w_blk[k] = 0;
    if (w_booted)
        hb_module.render(w_blk, n);
    g = (float)w_master / 4096.0f / 32768.0f;
    for (k = 0; k < n; k++) {
        w_out_l[k] = (float)w_blk[2 * k] * g;
        w_out_r[k] = (float)w_blk[2 * k + 1] * g;
    }
    w_frac += n * 1000u;
    while (w_frac >= 44100u) { w_now_ms++; w_frac -= 44100u; }
    if (w_booted && w_now_ms - w_last_draw >= DRAW_MS) {
        w_last_draw = w_now_ms;
        hb_module.draw(0);
    }
}

/* the panel: a change of the masks as fm1-dock's events (ids: buttons OCT- OCT+ FX .. REC, encoders SELECT, ALGORITHM,
 * KNOB 1..4, PRESETS) */
EXPORT void web_buttons(uint32_t m)
{
    uint32_t b, ch = m ^ w_held_btn;
    w_held_btn = m;
    if (!w_booted)
        return;
    for (b = 0; b < 14u; b++)
        if (ch >> b & 1u) {
            uint32_t id = b < 12u ? b + 2u : b - 12u;   /* label bit -> fm1-dock's id */
            hb_module.ui((m >> b & 1u ? HB_EV_BTN_DOWN : HB_EV_BTN_UP) | id, 0);
        }
}
EXPORT void web_keys(uint32_t m)
{
    uint32_t k, ch = m ^ w_held_keys;
    w_held_keys = m;
    if (!w_booted)
        return;
    for (k = 0; k < NKEYS; k++)
        if (ch >> k & 1u)
            hb_module.ui((m >> k & 1u ? HB_EV_KEY_DOWN : HB_EV_KEY_UP) | k, 0);
}
EXPORT void web_enc(int role, int32_t n)
{
    static const uint8_t id_of[7] = {HB_ENC_SELECT, HB_ENC_ALGORITHM, HB_ENC_PRESETS, HB_ENC_KNOB1, HB_ENC_KNOB2,
                                     HB_ENC_KNOB3, HB_ENC_KNOB4};
    if (w_booted && role >= 0 && role < 7 && n)
        hb_module.ui(HB_EV_ENC | id_of[role], n);
}
EXPORT void web_master(uint32_t v) { w_master = v > 4096u ? 4096u : v; }
/* MIDI in as a USB-MIDI packet (port 0: USB): code index, status, data 1, data 2 */
EXPORT void web_midi_in(uint32_t port, uint32_t pkt)
{
    (void)port;
    if (w_booted && hb_module.midi)
        hb_module.midi(pkt >> 8 & 0xFFu, pkt >> 16 & 0xFFu, pkt >> 24 & 0xFFu);
}

EXPORT uint16_t *web_fb(void) { return w_screen; }
EXPORT uint32_t web_blits(void) { return w_blits; }
EXPORT uint32_t web_now(void) { return w_now_ms; }
EXPORT uint32_t web_lit_buttons(void) { return w_lit_btn; }
EXPORT uint32_t web_lit_keys(void) { return w_lit_keys; }
EXPORT uint32_t web_dim_buttons(void) { return w_dim_btn; }
EXPORT uint32_t web_dim_keys(void) { return w_dim_keys; }

/* what it keeps, as objects the page gives back before web_boot */
EXPORT uint32_t web_nobj(void) { return NOBJ; }
EXPORT uint32_t web_store_max(void) { return HB_BANK_MAX; }
EXPORT uint8_t *web_store(uint32_t o) { w_store_ready(); return o < NOBJ ? w_store[o] : 0; }
EXPORT int web_store_len(uint32_t o) { w_store_ready(); return o < NOBJ ? w_store_len[o] : -1; }
EXPORT void web_store_set_len(uint32_t o, int n)
{
    w_store_ready();
    if (o < NOBJ)
        w_store_len[o] = n < 0 ? -1 : n > (int)HB_BANK_MAX ? (int)HB_BANK_MAX : n;
}
EXPORT uint32_t web_store_writes(void) { return w_store_writes; }
