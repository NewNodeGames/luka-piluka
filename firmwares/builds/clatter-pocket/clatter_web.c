/* SPDX-License-Identifier: GPL-3.0-only */
/* CLATTER Pocket (clickysteve/clatter-pocket) in the browser, for Luka. Its own site emulates the whole FM-1 (fm1-emu)
 * running the device image; this is a native build instead: the same engine (the LXR-02's synthesis, packed tables, no
 * FX bus, as the FM-1 build links it), sequencer and panel, driven here as firmware/fm1/replace/clatter_pocket_app.c
 * drives them on the FM-1 (its control poll, paint, LEDs, MIDI and the audio hook), on a host made here. Nothing of
 * clatter-pocket is changed; built by builds/clatter-pocket/build.sh.
 *
 * It gives the page fm1-base's web interface (the "x0x" family in Luka's ui/web/native-worklet.js): web_render pulls
 * sound, web_fb is the screen (RGB565 high byte first), buttons and keys as masks, buttons by label (FX .. REC, then
 * OCT-, OCT+), encoders by role (SELECT, ALGORITHM, PRESETS, KNOB 1..4), MASTER 0..4096, MIDI in as USB-MIDI packets,
 * the lights as masks, and its saved projects (the store's four flash sectors) as one object the page keeps.
 * The device's time is the sound's: the control poll runs every POLL_MS of it. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "pocket_lxr.h"
#include "pocket_midi.h"
#include "pocket_panel.h"
#include "pocket_seq.h"

#define EXPORT __attribute__((used, visibility("default")))
#define RATE 44100u
#define POLL_MS 5u
#define STATUS_MS 500u

/* ------------------------------------------------ the store's flash (ui/pocket_store.c: four sectors at 0xE5000) --- */
#define W_FLASH_SIZE 0x100000u                 /* (what fm1_flash_size says: the FM-1's user partition reaches past the store) */
#define W_STORE_AT 0xE5000u
#define W_STORE_BYTES (4u * 4096u)
static uint8_t w_flash[W_STORE_BYTES];
static uint32_t w_flash_writes, w_flash_ready;
static void w_flash_init(void)
{
    if (!w_flash_ready) { memset(w_flash, 0xff, sizeof w_flash); w_flash_ready = 1; }
}
uint32_t fm1_flash_size(void) { return W_FLASH_SIZE; }
int fm1_flash_read(uint32_t offset, void *data, size_t bytes)
{
    uint8_t *d = data;
    w_flash_init();
    if ((uint64_t)offset + bytes > W_FLASH_SIZE) return -1;
    for (size_t i = 0; i < bytes; i++) {   /* outside the store: blank, as a FM-1 that never had stock samples there */
        uint32_t a = offset + (uint32_t)i;
        d[i] = a >= W_STORE_AT && a < W_STORE_AT + W_STORE_BYTES ? w_flash[a - W_STORE_AT] : 0xff;
    }
    return 0;
}
int fm1_flash_erase(uint32_t offset)
{
    w_flash_init();
    if (offset % 4096u || offset < W_STORE_AT || offset >= W_STORE_AT + W_STORE_BYTES) return -1;
    memset(w_flash + (offset - W_STORE_AT), 0xff, 4096u);
    w_flash_writes++;
    return 0;
}
int fm1_flash_write(uint32_t offset, const void *data, size_t bytes)
{
    const uint8_t *s = data;
    w_flash_init();
    if (offset < W_STORE_AT || (uint64_t)offset + bytes > W_STORE_AT + W_STORE_BYTES) return -1;
    for (size_t i = 0; i < bytes; i++) {
        uint8_t *f = &w_flash[offset - W_STORE_AT + i];
        if (s[i] & ~*f) return -4;             /* (NOR flash: needs an erase first, as the store expects) */
        *f &= s[i];
    }
    w_flash_writes++;
    return 0;
}

/* -------------------------------------------------------------------------------- the panel, as the app runs it --- */
static struct pocket_panel w_panel;
static struct pocket_panel_status w_status;
static uint16_t w_band[POCKET_SCREEN_W * POCKET_BAND_ROWS];
static uint16_t w_screen[POCKET_SCREEN_W * POCKET_SCREEN_H];   /* RGB565 high byte first, as the panel takes it */
static uint32_t w_blits, w_now_ms, w_frac, w_last_poll, w_status_ms, w_booted, w_ready;
static uint32_t w_held_btn, w_held_keys, w_lit_btn, w_lit_keys;
static int16_t w_enc[POCKET_ENCODERS];
static uint32_t w_master = 3200;               /* 0..4096, from the page's MASTER */

static void w_paint(void)
{
    for (unsigned b = 0; b < POCKET_BANDS; b++) {
        if (!(w_panel.dirty & (1u << b))) continue;
        pocket_panel_draw_band(&w_panel, &w_status, b, w_band);
        for (unsigned i = 0; i < POCKET_SCREEN_W * POCKET_BAND_ROWS; i++) {
            uint16_t c = w_band[i];
            w_screen[b * POCKET_SCREEN_W * POCKET_BAND_ROWS + i] = (uint16_t)(c >> 8 | c << 8);
        }
        w_panel.dirty &= (uint16_t)~(1u << b);
        w_blits++;
    }
}

static void w_set_state(uint8_t next, const char *footer)
{
    w_panel.footer = footer;
    w_panel.dirty = (uint16_t)((1u << POCKET_BANDS) - 1u);
    w_status.state = next;
}

static uint32_t w_label(uint32_t lit)          /* bit per POCKET_BTN_* (the panel's ids) -> bit per label */
{
    uint32_t m = 0;
    for (uint32_t id = 0; id < 14u; id++)
        if (lit >> id & 1u) m |= 1u << (id >= 2u ? id - 2u : 12u + id);
    return m;
}

static void w_poll(void)
{
    struct pocket_panel_input in;
    pocket_panel_tick(&w_panel, w_now_ms - w_last_poll);
    w_last_poll = w_now_ms;
    if (w_ready) {
        in.keys = w_held_keys;
        in.buttons = w_held_btn;
        for (unsigned i = 0; i < POCKET_ENCODERS; i++) { in.encoders[i] = w_enc[i]; w_enc[i] = 0; }
        pocket_panel_apply(&w_panel, &in);
        w_lit_btn = w_label(pocket_panel_leds(&w_panel));
        w_lit_keys = pocket_panel_key_leds(&w_panel);
        pocket_panel_clock(&w_panel, pocket_midi_clock_poll(w_now_ms));
    }
    if (w_now_ms - w_status_ms >= STATUS_MS) {  /* the status lines (no CPU measure here: 0) */
        struct pocket_panel_status next = w_status;
        struct pocket_lxr_stats engine;
        w_status_ms = w_now_ms;
        pocket_lxr_stats_read(&engine);
        next.master = (uint8_t)(w_master * 127u / 4096u);
        if (w_ready) {
            next.dropped = engine.events_dropped;
            next.level = (uint8_t)((uint64_t)engine.peak_q23 * 100u / POCKET_Q23_MAX);
        }
        pocket_panel_update_status(&w_panel, &w_status, &next);
    }
    w_paint();
}

/* ------------------------------------------------------------------------------------------- the page's side --- */
EXPORT void web_boot(void)
{
    if (w_booted) return;
    w_booted = 1;
    w_flash_init();
    pocket_panel_init(&w_panel);
    /* (start(), at once: no SAFE MODE to wait for here) */
    if (pocket_lxr_init(1) != 0) { w_set_state(POCKET_STATE_ERROR, "ENGINE FAILED"); w_paint(); return; }
    pocket_lxr_set_dc_block(1);
    pocket_seq_init(RATE, POCKET_LXR_BLOCK, pocket_lxr_trigger_now);
    pocket_panel_start_sequencer(&w_panel);
    pocket_panel_restore_settings(&w_panel);
    pocket_lxr_set_block_hook(pocket_seq_block);
    w_panel.previous_buttons = w_held_btn;
    w_set_state(POCKET_STATE_READY, "");
    w_ready = 1;
    w_status_ms = w_now_ms - STATUS_MS;
    w_poll();
}

static int32_t w_blk[2 * 1024];
static float w_out_l[1024], w_out_r[1024];
EXPORT float *web_out_l(void) { return w_out_l; }
EXPORT float *web_out_r(void) { return w_out_r; }
EXPORT void web_render(uint32_t n)
{
    float g = (float)w_master / 4096.0f / 8388608.0f;
    if (n > 1024u) n = 1024u;
    n -= n % POCKET_LXR_BLOCK;                 /* (the page asks 128) */
    if (w_ready) pocket_lxr_render_q23(w_blk, n, 0);
    else memset(w_blk, 0, sizeof(int32_t) * 2u * n);
    for (uint32_t k = 0; k < n; k++) {
        w_out_l[k] = (float)w_blk[2 * k] * g;
        w_out_r[k] = (float)w_blk[2 * k + 1] * g;
    }
    w_frac += n * 1000u;
    while (w_frac >= RATE) { w_now_ms++; w_frac -= RATE; }
    if (w_booted && w_now_ms - w_last_poll >= POLL_MS) w_poll();
}

EXPORT void web_buttons(uint32_t m)            /* by label bit -> the panel's ids (OCT- OCT+ FX .. REC) */
{
    uint32_t held = 0;
    for (uint32_t b = 0; b < 14u; b++)
        if (m >> b & 1u) held |= 1u << (b < 12u ? b + 2u : b - 12u);
    w_held_btn = held;
}
EXPORT void web_keys(uint32_t m) { w_held_keys = m & ((1u << POCKET_KEYS) - 1u); }
EXPORT void web_enc(int role, int32_t n)       /* by role -> the panel's ids (SELECT, ALGORITHM, KNOB 1..4, PRESETS) */
{
    static const uint8_t id_of[7] = {POCKET_ENC_SELECT, POCKET_ENC_ALGORITHM, POCKET_ENC_PRESETS, POCKET_ENC_KNOB1,
                                     POCKET_ENC_KNOB2, POCKET_ENC_KNOB3, POCKET_ENC_KNOB4};
    if (role >= 0 && role < 7) w_enc[id_of[role]] += (int16_t)n;
}
EXPORT void web_master(uint32_t v) { w_master = v > 4096u ? 4096u : v; }
/* MIDI in as a USB-MIDI packet: clock and transport to the sequencer, note-ons to the panel (as the app does) */
EXPORT void web_midi_in(uint32_t port, uint32_t pkt)
{
    uint8_t m[3] = {(uint8_t)(pkt >> 8), (uint8_t)(pkt >> 16), (uint8_t)(pkt >> 24)};
    size_t n = m[0] >= 0xF8u ? 1u : (m[0] & 0xF0u) == 0xC0u || (m[0] & 0xF0u) == 0xD0u ? 2u : 3u;
    int ch, note, vel;
    (void)port;
    if (pocket_midi_clock(0, m, n, w_now_ms, w_ready)) return;
    if (w_ready && pocket_midi_note_on(m, n, &ch, &note, &vel))
        pocket_panel_midi(&w_panel, (unsigned)ch, (unsigned)note, (unsigned)vel);
}

EXPORT uint16_t *web_fb(void) { return w_screen; }
EXPORT uint32_t web_blits(void) { return w_blits; }
EXPORT uint32_t web_now(void) { return w_now_ms; }
EXPORT uint32_t web_lit_buttons(void) { return w_lit_btn; }
EXPORT uint32_t web_lit_keys(void) { return w_lit_keys; }

/* the store's sectors, as one object the page keeps and gives back before web_boot */
static int32_t w_store_len = -1;
EXPORT uint32_t web_nobj(void) { return 1; }
EXPORT uint32_t web_store_max(void) { return W_STORE_BYTES; }
EXPORT uint8_t *web_store(uint32_t o) { w_flash_init(); return o == 0 ? w_flash : 0; }
EXPORT int web_store_len(uint32_t o) { return o == 0 ? (w_flash_writes ? (int)W_STORE_BYTES : w_store_len) : -1; }
EXPORT void web_store_set_len(uint32_t o, int n) { if (o == 0) w_store_len = n == (int)W_STORE_BYTES ? n : -1; w_flash_ready = 1; }
EXPORT uint32_t web_store_writes(void) { return w_flash_writes; }
