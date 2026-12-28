// The program that the menu starts. The game lies at cartridge offset 0x200000, its save in FlashRAM.
#include "battery.h"
#include "clock.h"
#include "flash.h"
#include "run.h"
#include <libdragon.h>
#include <malloc.h>
#include <string.h>

enum { GAME = 0x10200000, SPARE = 0x180000 };      // SPARE: what the program needs besides the game

#ifdef MEASURE       // The same program with a recording of buttons, for its speed on the console
#include "console.h"
#include "measure.h"
#define BY_ITSELF
#endif
#ifdef BY_ITSELF     // For a test without anybody at the console, never for a card that someone plays from: A every 5 s on the pages, then three times
#define TITLE "Test: presses A by itself"
COLD static joypad_buttons_t buttons(void) {
    static uint32_t first; uint32_t now = get_ticks_ms(); if (!first) first = now;
    return (joypad_buttons_t){ .a = (now - first) % 5000 >= 4800 };
}
#else
#define TITLE NULL
COLD static joypad_buttons_t buttons(void) { joypad_poll(); return joypad_get_buttons(JOYPAD_PORT_1); }
#endif
// One page of text. A | in it: what is behind stands in a second column. wait: until someone presses A and lets go
COLD static void page(const char *title, const char *text, bool wait) {
    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE); rdpq_init();
    static rdpq_font_t *font; if (!font) { font = rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_VAR); rdpq_text_register_font(1, font); }
    rdpq_font_style(font, 0, &(rdpq_fontstyle_t){ .color = RGBA32(232, 232, 236, 255) }); rdpq_font_style(font, 1, &(rdpq_fontstyle_t){ .color = RGBA32(150, 200, 120, 255) });
    rdpq_attach_clear(display_get(), NULL); rdpq_set_mode_fill(RGBA32(16, 18, 24, 255)); rdpq_fill_rectangle(0, 0, 320, 240);
    rdpq_text_printf(&(rdpq_textparms_t){ .style_id = 1 }, 1, 32, 44, "%s", title);
    static const rdpq_textparms_t body = { .width = 260, .wrap = WRAP_WORD, .line_spacing = 3 }; const char *second = strchr(text, '|');
    rdpq_text_printn(&body, 1, 32, 68, text, second ? second - text : strlen(text));
    if (second) rdpq_text_print(&body, 1, 150, 68, second + 1);
    rdpq_detach_show(); rspq_wait();
    if (!wait) return;
    while (buttons().a) {}
    while (!buttons().a) {}
    while (buttons().a) {}
    rspq_wait(); display_close(); vi_close();       // As in screen_close()
}
COLD static void refuse(const char *title, const char *text) { page(title, text, false); while (1) {} }

#ifdef BY_ITSELF
COLD static uint8_t pad(void) { static int frame; frame++; return frame <= 180 && frame % 60 >= 50; }
#else
COLD static uint8_t pad(void) {
    joypad_poll(); joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1); joypad_buttons_t b = in.btn;
    bool right = b.d_right || in.stick_x > 40, left = b.d_left || in.stick_x < -40, up = b.d_up || in.stick_y > 40, down = b.d_down || in.stick_y < -40;
    return b.a | b.b << 1 | b.z << 2 | b.start << 3 | (right && !left) << 4 | (left && !right) << 5 | (up && !down) << 6 | (down && !up) << 7;
}
#endif

COLD int main(void) {
#ifdef MEASURE
    uint32_t *r = console_begin();
#endif
    joypad_init(); vi_init();       // One more than the closes, so the TV keeps its signal when the display closes
    uint32_t header[0x50 / 4] __attribute__((aligned(16))); data_cache_hit_writeback_invalidate(header, sizeof header); dma_read(header, GAME + 0x100, sizeof header);
    const uint8_t *h = (uint8_t *)header; int type = h[0x47], code = h[0x48]; uint32_t size = 0x8000u << (code & 15);
    if (code > 8) refuse("This game can't start", "Its header doesn't say how large it is. The file may be damaged.");
    if (size > (uint32_t)get_memory_size() - SPARE) refuse("This game is too large", get_memory_size() > 0x400000 ? "It has 8 MB, and it doesn't fit in memory." : "It has 4 MB or more and needs an Expansion Pak.");
    uint8_t *rom = memalign(16, size); if (!rom) refuse("This game is too large", "There is not enough memory for it.");
    data_cache_hit_writeback_invalidate(rom, size); dma_read(rom, GAME, size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (!gb_start(&cpu, &mem, rom, size)) refuse("This game can't start", type == 0x22 ? "Its cartridge has a motion sensor, which this emulator doesn't have." : type == 0xFC ? "It needs the Game Boy Camera." : "Its cartridge has a chip that this emulator doesn't have.");
#ifdef SHOW_CLOCK
    char text[40]; sprintf(text, "%lu", (unsigned long)clock_today()); page("Seconds since 1970", text, true);
#endif
    switch (battery_start(&mem, rom, flash_chip(), clock_today())) {
        case BATTERY_BIG: page("This game can't save here", "Its cartridge has more save memory than there is room for. You can play, but everything is gone when you switch off.\n\nA: play without saving", true); break;
        case BATTERY_FOREIGN: page("This save is not ours", "The save file of this game comes from another emulator or another game. It stays as it is, and nothing is saved.\n\nTo start a new save, rename the game's .sav file on the SD card, or delete it in the menu.\n\nA: play without saving", true); break;
        case BATTERY_PLAIN: page("This save is not ours", "The file may come from an emulator on a PC, so the game gets it. It stays as it is, and nothing you do now is saved.\n\nTo start a new save, rename the game's .sav file on the SD card, or delete it in the menu.\n\nA: play without saving", true); break;
        case BATTERY_NO_CHIP: page("This game can't save here", "The cartridge gives the emulator no save memory.\n\nA: play without saving", true); break;
        default: break;
    }
    page(TITLE ? TITLE : mem.color_game ? "Game Boy Color" : "Game Boy", "D-pad or stick\nA, B, Start\nZ\nR\n\nA: start the game|Move\nthe same\nSelect\nSize of the picture", true);
#ifdef MEASURE
    measure(&cpu, &mem, r); screen_close(); measure_print(r); console_end(FRAMES);
#endif
    screen_t screen = SCREEN_FITTED; run_start(screen); bool was = false, told = false;
    while (1) {
        run_frame(&cpu, &mem, pad(), 0); bool r = joypad_get_buttons(JOYPAD_PORT_1).r;
        if (r && !was) screen_open(screen = (screen + 1) % 3);
        was = r;
#ifdef FAIL_AFTER       // To look at the page
        static int frames; if (++frames == FAIL_AFTER) gSave.failed = true;
#endif
        if (gSave.failed && !told) {
            told = true; screen_close();
            page("Saving failed", "The cartridge didn't keep what we wrote. The last good save stays. You can go on, but new saves are gone when you switch off.\n\nA: go on", true); screen_open(screen);
        }
    }
}
