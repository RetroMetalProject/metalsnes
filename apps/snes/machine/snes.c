// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * MetalSnes: the Super Nintendo and Super Famicom for components/emu_platform, on arqSNES (third_party/arqsnes) called directly,
 * a frame at a time, in its Fast mode on one core.
 *
 * The picture: each line the core finishes is made 32-bit straight into the platform's frame, 256 wide or 512, 224 lines (PAL
 * games may have 239), twice as many rows when a game interlaces (a field a frame, the other field's rows kept). picture_size
 * gives the platform each frame's size: always 4:3, scaled by the HVS on HDMI.
 * The sound: the DSP's own samples, stereo, about 32040 a second; the platform stretches them to the frame's time.
 */
#include "snes.h"                       // arqSNES's
#include "fastppu.h"
#include <stdio.h>
#include <stdlib.h>

#include "emu_platform.h"
#include "emu_outer.h"
extern const emu_outer_t snes_outer;    // snes_outer.c

#define WIDE 512
#define TALL 478                        // PAL's 239 lines interlaced
#define PITCH (WIDE * 4)
#define MAX_SOUND 2048                  // frames of sound: a video frame has 534, or 641 at 50 Hz

#ifdef SNES_BENCH
void bench_start(void);
void bench_run(void (*one)(uint16_t), const emu_machine_t *m, uint32_t crc);
int bench_stat(char *out, size_t n);
extern const emu_machine_t SNES_MACHINE;
#endif

static const char *const EXTS[] = { ".sfc", ".smc", ".swc", ".fig", NULL };

static bool s_loaded, s_battery, s_interlaced;
static int s_width = 256, s_height = 224, s_multitap;
static uint32_t s_crc;
static char s_error[96];
static int16_t s_sound[2 * MAX_SOUND];
static int s_sound_n;
static uint16_t s_pads[EMU_PADS];
#ifdef SNES_CORES                       // the Pi 3: the drawing on two of its other cores and the sound on the last (cores.h)
bool snes_threads = true;
#else
bool snes_threads = false;              // the PC's tests set it
#endif
const char *snes_bios = "SNES/BIOS";    // the chips' firmware (the PC's runner has its own)

/* ---- the picture */

static u32 s_crop_x = 26, s_crop_y = 9, s_crop_h = 224;         // the canvas's part shown, as the last frame's
static uint32_t s_row_stamp[CANVAS_HEIGHT], s_stamp = 1;        // the canvas's rows already made this frame
static bool s_row_wide[TALL];

// Two of the canvas's pixels (4 bits of brightness over 15 of colour) a console's pixel: made 32-bit, the left one, while the two are
// the same; else a high-resolution line, 512
// Brightness N is (N + 1) / 16, and 0 black: games load their graphics behind it (Seiken Densetsu 3)
static inline u32 level(u32 p) { const u32 b = p >> 15 & 15; return b + (b != 0); }
static bool convert(const u32 *restrict from, uint32_t *restrict to, bool mixed)
{
    u32 pairs = 0;
    for (int x = 0; x < 256; x++) {
        const u32 p = from[2 * x], l = level(p);
        pairs |= p ^ from[2 * x + 1];
        // 31 * 16 * 33 / 64 is 255: the 5 bits as 8 at full brightness
        to[x] = 0xFF000000u | ((p & 31) * l * 33 >> 6) << 16 | ((p >> 5 & 31) * l * 33 >> 6) << 8 | ((p >> 10 & 31) * l * 33 >> 6);
    }
    if (!pairs) return false;
    if (mixed) {       // transparency by turns of pixels: mixed, as a TV
        for (int x = 0; x < 256; x++) {
            const u32 p = from[2 * x + 1], l = level(p);
            const u32 c = ((p & 31) * l * 33 >> 6) << 16 | ((p >> 5 & 31) * l * 33 >> 6) << 8 | ((p >> 10 & 31) * l * 33 >> 6);
            to[x] = 0xFF000000u | ((to[x] & 0xFEFEFE) >> 1) + ((c & 0xFEFEFE) >> 1) + (to[x] & c & 0x010101);
        }
        return false;
    }
    for (int x = 0; x < WIDE; x++) {
        const u32 p = from[x], l = level(p);
        to[x] = 0xFF000000u | ((p & 31) * l * 33 >> 6) << 16 | ((p >> 5 & 31) * l * 33 >> 6) << 8 | ((p >> 10 & 31) * l * 33 >> 6);
    }
    return true;
}

static uint32_t *row_of(u32 row) { return (uint32_t *)(emu_framebuffer() + row * PITCH); }

// On the drawing's cores, if it has them, two at once for two rows; videoFrame comes after all of a frame's are done.
// A line the fast renderer finished, for a place of the canvas: made at once where the picture shows it, not written in the canvas
static void line_drawn(uint32_t *at, const uint32_t *pixels, bool mixed)
{
    const u32 row = (u32)(at - ppuCanvas) / CANVAS_WIDTH;
    if (row - s_crop_y < s_crop_h && at == &ppuCanvas[row * CANVAS_WIDTH + s_crop_x]) {
        s_row_wide[row - s_crop_y] = convert(pixels, row_of(row - s_crop_y), mixed);
        s_row_stamp[row] = s_stamp;
    } else if (pixels != at) {
        memcpy(at, pixels, 512 * sizeof(u32));
        ppuCanvasDirty(at);
    }
}

void videoFrame(const u32 *canvas)      // the core's: a frame is done; the lines it drew by its exact renderer are in the canvas
{
    const bool interlace = ppu.state.interlace;
    const u32 k = interlace ? 2 : 1;
    // what a TV shows, as arqSNES's own frontend crops it
    const bool tall = sys.pal && ppu.io.overscan;
    const u32 x = sys.pal ? 22 : 26, y = (sys.pal ? tall ? 21 : 29 : 9) * k, h = (tall ? 239 : 224) * k;
    const bool same = x == s_crop_x && y == s_crop_y && h == s_crop_h;
    s_stamp++;
    if (!emu_frame_shown()) return;
    if (!same) {                        // the rows made for the last crop are in its places: moved, the top ones first or last
        const u32 from = s_crop_y, n = s_crop_h;
        s_crop_x = x; s_crop_y = y; s_crop_h = h;
        const int d = (int)from - (int)y;
        for (u32 i = 0; i < h; i++) {
            const u32 r = d > 0 ? h - 1 - i : i, o = y + r - from;
            if (s_row_stamp[y + r] == s_stamp - 1 && o < n) {
                memmove(row_of(r), row_of(o), PITCH);
                s_row_wide[r] = s_row_wide[o];
            }
        }
    }
    const u32 field = interlace ? (ppu.counter.field ^ y) & 1 : 0;
    const bool mixed = ppu.io.pseudoHires && ppu.io.bgMode != 5 && ppu.io.bgMode != 6;
    bool wide = false;
    for (u32 r = field; r < h; r += k) {
        if (s_row_stamp[y + r] != s_stamp - 1) s_row_wide[r] = convert(&canvas[(y + r) * CANVAS_WIDTH + x], row_of(r), mixed);
        wide |= s_row_wide[r];
    }
    if (interlace && !s_interlaced) {   // the first field: its rows in the other's places too
        for (u32 r = field; r < h; r += 2) {
            memcpy(row_of(r ^ 1), row_of(r), PITCH);
            s_row_wide[r ^ 1] = s_row_wide[r];
        }
    }
    for (u32 r = 0; interlace && r < h; r++) wide |= s_row_wide[r];
    if (wide) {
        for (u32 r = 0; r < h; r++) {
            if (s_row_wide[r]) continue;
            uint32_t *const p = row_of(r);
            for (int i = 255; i >= 0; i--) p[2 * i] = p[2 * i + 1] = p[i];
            s_row_wide[r] = interlace;  // kept for the next field as it is now
        }
    }
    s_interlaced = interlace;
    s_width = wide ? WIDE : 256;
    s_height = (int)h;
}

/* ---- the sound, the pads, the firmware */

void audioSample(s16 left, s16 right)
{
    if (s_sound_n < MAX_SOUND) {
        s_sound[2 * s_sound_n] = left;
        s_sound[2 * s_sound_n++ + 1] = right;
    }
}

// The platform's six-button pad by the places of its buttons (emu_kernel.cpp, CollectPads6): west A, south B, east C, LB X,
// north Y, RB Z; the keyboard's A S D over Z X C are L X R over Y B A
u16 inputPoll(int pad)                  // 0 the first port's, 1 the second's (1 to 4 a multitap's there)
{
    static const struct { uint16_t from; uint8_t to; } MAP[] = {
        { EMU_PAD6_B, PAD_B }, { EMU_PAD6_A, PAD_Y }, { EMU_PAD6_MODE, PAD_SELECT }, { EMU_PAD6_START, PAD_START }, { EMU_PAD6_UP, PAD_UP },
        { EMU_PAD6_DOWN, PAD_DOWN }, { EMU_PAD6_LEFT, PAD_LEFT }, { EMU_PAD6_RIGHT, PAD_RIGHT }, { EMU_PAD6_C, PAD_A }, { EMU_PAD6_Y, PAD_X },
        { EMU_PAD6_X, PAD_L }, { EMU_PAD6_Z, PAD_R } };
    if (pad < 0 || pad >= EMU_PADS) return 0;
    const uint16_t p = s_pads[pad];
    unsigned b = 0;
    for (unsigned i = 0; i < sizeof(MAP) / sizeof(*MAP); i++) if (p & MAP[i].from) b |= 1u << MAP[i].to;
    // a pad can't press left with right, or up with down (a keyboard can): some games go wrong
    const unsigned v = 1u << PAD_UP | 1u << PAD_DOWN, h = 1u << PAD_LEFT | 1u << PAD_RIGHT;
    if ((b & v) == v) b &= ~v;
    if ((b & h) == h) b &= ~h;
    return (u16)b;
}
u16 inputPollKeys(int port) { (void)port; return 0; }
void inputPollMouse(int port, int *x, int *y, bool *left, bool *right) { (void)port; *x = *y = 0; *left = *right = false; }
void inputPollGun(int gun, int *x, int *y, u8 *buttons) { (void)gun; *x = *y = -1; *buttons = 0; }
void inputRumble(int port, u8 strong, u8 weak) { (void)port; (void)strong; (void)weak; }

bool cartFirmware(const char *name, u8 *data, size_t size)
{
    char path[300];
    snprintf(path, sizeof(path), "%s/%s", snes_bios, name);
    FILE *const f = fopen(path, "rb");
    if (!f) return false;
    const bool ok = fread(data, size, 1, f) == 1;
    fclose(f);
    return ok;
}

/* ---- the cartridge's header */

static bool header_at(const uint8_t *h)
{
    const unsigned sum = h[0x1E] | h[0x1F] << 8, inverse = h[0x1C] | h[0x1D] << 8;
    return (sum ^ inverse) == 0xFFFF && (sum != 0 || inverse != 0) && h[0x17] >= 1 && h[0x17] <= 0x0D;
}

// Whether the header says a battery keeps the RAM (its chip byte's low half); without a header, that there may be one
static bool has_battery(const uint8_t *rom, size_t size)
{
    static const uint32_t AT[] = { 0x7FC0, 0xFFC0, 0x40FFC0 };
    const size_t skip = size % 0x8000 == 512 ? 512 : 0;
    for (int i = 0; i < 3; i++) {
        if (skip + AT[i] + 0x40 > size || !header_at(rom + skip + AT[i])) continue;
        const unsigned n = rom[skip + AT[i] + 0x16] & 15;
        return n == 2 || n == 5 || n == 6 || n == 9 || n == 10;
    }
    return true;
}

static void unload(void)
{
    s_loaded = false;
}

static esp_err_t load(const char *name, uint8_t *rom, size_t size)
{
    unload();
    s_error[0] = 0;
    static bool ready;
    if (!ready) systemTables();
    ready = true;
    systemClearPowerOn = true;
    necdspHle = 0;                      // cartLoad sets it only for a game with the chip
    if (size < 32768 || !cartLoad(rom, (u32)size)) {
        if (cart.missing[0] && strstr(cart.missing, ".rom")) snprintf(s_error, sizeof(s_error), "Its cartridge's chip needs %s in %s", cart.missing, snes_bios);
        else if (cart.missing[0]) snprintf(s_error, sizeof(s_error), "Not supported: %s", cart.missing);
        return ESP_ERR_NOT_SUPPORTED;
    }
    if (cart.icd) {
        snprintf(s_error, sizeof(s_error), "The Super Game Boy isn't supported");
        return ESP_ERR_NOT_SUPPORTED;
    }
    systemFast = systemBalanced = true;
    systemSoundFlush();
    systemPictureThread = systemSoundThread = snes_threads;
    systemFrameAtTop = true;
    systemFrameAtVblank = true;         // the pads are read just before the game reads them
    systemRecompiler = gsuJitEnabled = true;
    inputSetDevice(0, DEVICE_PAD);
    inputSetDevice(1, s_multitap ? DEVICE_MULTITAP : DEVICE_PAD);
    fastPpuSetSink(line_drawn);
    s_interlaced = false;
    s_width = 256;
    s_height = 224;
    s_sound_n = 0;
    memset(s_pads, 0, sizeof(s_pads));
    memset(emu_framebuffer(), 0, (size_t)TALL * PITCH);
    systemLoad(cart.pal);
    fastPpuThreads(2);
    // Dirt Racer waits for its sound program's start in a moment an interrupt may cover: it does at arqSNES's 32040 Hz and up to 32050,
    // at none other tried from 31950 to 32140. The crystal's nominal rate
    const size_t skip = size % 0x8000 == 512 ? 512 : 0;
    if (!memcmp(rom + skip + 0x7FC0, "DIRT RACER  ", 12)) sys.apuFrequency = 32000.0 * 768.0;
    systemPower(false);
    cpuFastReplan();
    s_crc = emu_crc32(0, rom, size);
    s_battery = cart.saveRamSize && has_battery(rom, size);
    s_loaded = true;
#ifdef SNES_BENCH
    FILE *const no = fopen("SNES/BENCH/nojit", "rb");   // without the recompiler
    systemRecompiler = gsuJitEnabled = !no;
    if (no) fclose(no);
    bench_start();
#endif
    printf("snes: %s: %u bytes, %s, board %s, RAM %u%s\n", name, (unsigned)size, cart.pal ? "PAL" : "NTSC", cart.board,
           (unsigned)cart.saveRamSize, s_battery ? " with a battery" : "");
    return ESP_OK;
}

static const char *load_error(void) { return s_error[0] ? s_error : NULL; }

/* ---- a frame */

static void run_frame(void)
{
    systemRunFrame();
    fastPpuFence();                     // the lines after the picture's last: the platform shows the frame now
}

#ifdef SNES_BENCH                       // bench.cpp: the game plays by itself, timed
static void bench_one(uint16_t b)
{
    memset(s_pads, 0, sizeof(s_pads));
    s_pads[0] = b;
    s_sound_n = 0;
    ppuSkipPicture = false;
    run_frame();
}
#endif

static void frame6(const uint16_t pads[EMU_PADS])
{
#ifdef SNES_BENCH
    bench_run(bench_one, &SNES_MACHINE, s_crc);
    return;
#endif
    memcpy(s_pads, pads, sizeof(s_pads));
    s_sound_n = 0;
    ppuSkipPicture = !emu_frame_shown();
    run_frame();
}

static void frame(const uint8_t pads[EMU_PADS])         // not called: frame6
{
    static const uint16_t none[EMU_PADS];
    (void)pads;
    frame6(none);
}

static bool pal(void) { return s_loaded && cart.pal; }
static int mapper(void) { return -1; }
static void picture_size(int *w, int *h) { *w = s_width; *h = s_height; }
static const int16_t *samples(int *n) { *n = 0; return NULL; }
static const int16_t *samples_stereo(int *n) { *n = s_sound_n; return s_sound; }
static void reset(void) { if (s_loaded) systemPower(true); }    // the console's button

static uint8_t *battery(size_t *len)
{
#ifdef SNES_BENCH                       // the player's saves neither read nor written
    *len = 0;
    return NULL;
#endif
    *len = s_loaded && s_battery ? cart.saveRamSize : 0;
    return *len ? cart.saveRam : NULL;
}

/* ---- save states: the core's own (its structures as they are in memory: another version's are refused), after a header */

typedef struct { char magic[8]; uint32_t crc, hle, whole, bytes; } state_header_t;
#define MAGIC "MSNESS01"

static int state_save(const char *path)
{
    const size_t size = stateSize();
    uint8_t *const data = calloc(1, size);
    if (!data) return -1;
    bool ok = stateSave(data, size);
    size_t n = size;
    while (n && !data[n - 1]) n--;      // its end is the next frame's part drawn already, mostly none
    const state_header_t h = { MAGIC, s_crc, (uint32_t)necdspHle, (uint32_t)size, (uint32_t)n };
    FILE *const f = ok ? fopen(path, "wb") : NULL;
    ok = f && fwrite(&h, sizeof(h), 1, f) == 1 && fwrite(data, n, 1, f) == 1;
    if (f && fclose(f) != 0) ok = false;
    free(data);
    return ok ? 0 : -1;
}

static int state_load(const char *path)
{
    FILE *const f = fopen(path, "rb");
    if (!f) return -1;
    const size_t size = stateSize();
    state_header_t h;
    bool ok = fread(&h, sizeof(h), 1, f) == 1 && !memcmp(h.magic, MAGIC, 8) && h.crc == s_crc && h.hle == (uint32_t)necdspHle && h.whole == size &&
              h.bytes && h.bytes <= size;
    uint8_t *const data = ok ? calloc(1, size) : NULL;
    ok = data && fread(data, h.bytes, 1, f) == 1;
    fclose(f);
    if (ok) ok = stateLoad(data, size);
    free(data);
    return ok ? 0 : -1;
}

static void stat(char *out, size_t n)
{
#ifdef SNES_BENCH
    const int k = bench_stat(out, n);
    out += k; n -= k;
#endif
    snprintf(out, n, "snes_pal %d snes_board %s snes_rom %u snes_ram %u snes_battery %d snes_crc %08lx snes_picture %dx%d snes_dsp_hle %d"
             " snes_pads 0x%03x,0x%03x,0x%03x,0x%03x", pal(), s_loaded ? cart.board : "none", s_loaded ? (unsigned)cart.romSize : 0,
             s_loaded ? (unsigned)cart.saveRamSize : 0, s_loaded && s_battery, (unsigned long)s_crc, s_width, s_height, necdspHle, s_pads[0], s_pads[1],
             s_pads[2], s_pads[3]);
}

// The game list's release: the header's country
static bool release(const char *path, char tag[8], char info[64], bool *marked)
{
    FILE *const f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f), skip = size % 0x8000 == 512 ? 512 : 0;
    static const long AT[] = { 0x7FC0, 0xFFC0, 0x40FFC0 };
    uint8_t h[0x30];
    bool found = false;
    for (int i = 0; i < 3 && !found; i++) found = fseek(f, skip + AT[i], SEEK_SET) == 0 && fread(h, sizeof(h), 1, f) == 1 && header_at(h);
    fclose(f);
    if (!found) return false;
    static const char *const LANDS[] = { "Japan", "North America", "Europe", "Scandinavia", "Finland", "Denmark", "France", "the Netherlands",
        "Spain", "Germany", "Italy", "China", "Indonesia", "South Korea", "all regions", "Canada", "Brazil", "Australia" };
    const unsigned c = h[0x19];
    *marked = (c >= 2 && c <= 0x0C) || c == 0x11;       // 50 Hz
    snprintf(tag, 8, "%s", *marked ? "EUR" : c == 0 ? "JPN" : "USA");
    snprintf(info, 64, "%s, %d Hz", c < sizeof(LANDS) / sizeof(*LANDS) ? LANDS[c] : "region unknown", *marked ? 50 : 60);
    return true;
}

/* ---- the machine's row: a multitap in the second port, for three and four players */

static const char *multitap_label(int v) { return v ? "YES" : "NO"; }
static const char *multitap_set(int v)
{
    if (v == s_multitap) return NULL;
    s_multitap = v;
    return s_loaded ? "From the game's next start" : NULL;
}
static const emu_setting_t MORE[] = { { "MULTITAP", 2, 0, multitap_label, multitap_set, EMU_ROW_INPUT | EMU_ROW_PER_GAME } };

// The platform's byte colours: not used by a 32-bit frame
static const char *palette_label(int p) { (void)p; return "RGB"; }
static uint32_t color_rgb(uint8_t v, int p) { (void)v; (void)p; return 0; }
static cvbsfb_yuv_t color(uint8_t v, int p) { (void)v; (void)p; return (cvbsfb_yuv_t){0, 0, 0}; }

const emu_machine_t SNES_MACHINE = {
    .id = "snes", .title = "METALSNES", .dir = "SNES", .exts = EXTS, .ui = &emu_outer_ui, .outer = &snes_outer,
    .pitch = PITCH, .palettes = 1, .palette_label = palette_label, .color = color, .color_rgb = color_rgb,
    .load = load, .load_error = load_error, .unload = unload, .pal = pal, .mapper = mapper, .frame = frame, .frame6 = frame6,
    .samples = samples, .samples_stereo = samples_stereo, .reset = reset, .battery = battery, .state_save = state_save,
    .state_load = state_load, .stat = stat, .rgb32 = true, .tv_width = true, .release = release,
    .picture_size = picture_size, .picture_max_w = WIDE, .picture_max_h = TALL, .more_settings = MORE, .more_settings_n = 1,
};
