// The four channels. Nothing happens until a register, an envelope or a length changes a channel.
// Then its changes of level up to that time go into s->steps, and sound_mix adds them up.
// How the hardware behaves: SameBoy (Expat license) and Pan Docs. The code is ours.
#include "sound.h"
#include <string.h>

#define NR(n) s->regs[(n) - 10]         // NR10 is NR(10), NR52 needs its address
enum { R10 = 0x00, R52 = 0x16, WAVE = 0x20 };
static const uint8_t duties[4] = { 0x80, 0x81, 0xE1, 0x7E };    // Bit n: level at step n
static inline bool before(uint32_t a, uint32_t b) { return (int32_t)(a - b) < 0; }

static inline void change(sound_t *s, uint32_t time, int left, int right) {
    uint32_t t = time - s->start; int32_t *a = s->steps[t / SOUND_STEP]; int late = t % SOUND_STEP;
    a[0] += left * (SOUND_STEP - late); a[2] += left * late;
    a[1] += right * (SOUND_STEP - late); a[3] += right * late;
}
static inline void set(sound_t *s, channel_t *c, uint32_t time, int level) {
    c->level = level;
    int v = c->dac ? 15 - 2 * level : 0, left = v * c->gain[0], right = v * c->gain[1];
    if (left == c->out[0] && right == c->out[1]) return;
    change(s, time, left - c->out[0], right - c->out[1]);
    c->out[0] = left; c->out[1] = right;
}

static void run_square(sound_t *s, channel_t *c, uint32_t time) {
    if (!c->running || before(time, c->next)) return;
    int duty = duties[s->regs[c == s->channel ? 0x01 : 0x06] >> 6]; uint32_t step = c->period * 2;
    if (c->single) {
        c->single = c->quiet = false; c->index = (c->index + 1) & 7; c->bit = duty >> c->index & 1;
        if (c->active) set(s, c, c->next, c->bit * c->volume);
        c->next += step;
    }
    while (!before(time, c->next)) {
        int run = 1; while ((duty >> ((c->index + run) & 7) & 1) == c->bit) run++;
        uint32_t edge = c->next + (run - 1) * step;
        if (!c->active || !c->volume || before(time, edge)) {
            uint32_t n = (time - c->next) / step + 1;
            c->index = (c->index + n) & 7; c->bit = duty >> c->index & 1; c->next += n * step;
            return;
        }
        c->index = (c->index + run) & 7; c->bit ^= 1; c->next = edge + step;
        set(s, c, edge, c->bit * c->volume);
    }
}

static int wave_level(channel_t *c) { return (c->index & 1 ? c->byte & 15 : c->byte >> 4) >> c->shift; }
static void run_wave(sound_t *s, channel_t *c, uint32_t time) {
    if (!c->running || before(time, c->next)) return;
    const uint8_t *wave = s->regs + WAVE; uint32_t step = c->period;
    if (!c->active || c->shift == 4 || step < 4) {
        uint32_t n = (time - c->next) / step + 1, at = c->next; c->next += n * step;
        if (!c->active) { if (!s->color) c->byte = 0xFF; return; }
        c->index = (c->index + n) & 31; c->byte = wave[c->index / 2];
        // Above 16 kHz only the mean is left
        int sum = 0; if (c->shift < 4) for (int i = 0; i < 16; i++) sum += (wave[i] >> 4 >> c->shift) + ((wave[i] & 15) >> c->shift);
        set(s, c, at, (sum + 16) / 32);
        return;
    }
    do {
        c->index = (c->index + 1) & 31; c->byte = wave[c->index / 2];
        int level = wave_level(c); if (level != c->level) set(s, c, c->next, level);
        c->next += step;
    } while (!before(time, c->next));
}

// n steps of the shift register, at most 8, or 4 when it is narrow
static inline unsigned shift_noise(unsigned x, int n, bool narrow) {
    unsigned in = ~(x ^ x >> 1) & ((1 << n) - 1); x >>= n;
    return narrow ? (x & ~(0x4040 * ((2 << (n - 1)) - 1) >> (n - 1))) | in << (15 - n) | in << (7 - n) : x | in << (15 - n);
}
// One step with a given new bit
static inline unsigned push_noise(unsigned x, int in, bool narrow) { return narrow ? (x >> 1 & ~0x4040) | in * 0x4040 : x >> 1 | in << 14; }
static void run_noise(sound_t *s, channel_t *c, uint32_t time) {
    if (!c->running || before(time, c->next)) return;
    int shift = s->regs[0x12] >> 4, d = c->divisor; uint32_t n = (time - c->next) / d + 1;
    if (c->active && shift < 14) {
        uint32_t to_step = ((1u << shift) - c->count) & ((2u << shift) - 1); if (!to_step) to_step = 2u << shift;
        uint32_t step = (uint32_t)d << (shift + 1), t = c->next + (to_step - 1) * d; unsigned x = c->state;
        if (n >= to_step && c->stale) {
            c->stale = false; x = c->state = push_noise(x, c->latch, c->narrow);
            int l = x & 1 ? c->volume : 0; if (l != c->level) set(s, c, t, l);
            t += step;
        }
        if (step < 24) {       // 4, 8 or 16: whole samples at once
            uint32_t from = s->start + ((t - s->start + SOUND_STEP - 1) & -SOUND_STEP);
            for (; !before(time, t) && before(t, from); t += step) { x = shift_noise(x, 1, c->narrow); int l = x & 1 ? c->volume : 0; if (l != c->level) set(s, c, t, l); }
            int samples = (int32_t)(time - from) / SOUND_STEP;
            if (t - from >= step) samples = 0;
            if (samples > 0) {
                static const uint8_t ones[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };
                int group = step == 16 || c->narrow ? 4 : 8, groups = SOUND_STEP / step / group, offset = t - from, was = 0;
                int left = -2 * c->volume * c->gain[0], right = -2 * c->volume * c->gain[1], bit = c->level != 0;
                set(s, c, from, 0);
                int32_t *a = s->steps[(from - s->start) / SOUND_STEP];
                for (int i = 0; i < samples; i++, a += 2) {
                    int sum = 0;
                    for (int g = 0; g < groups; g++) { unsigned b = x >> 1; sum += ones[b & 15]; if (group == 8) sum += ones[b >> 4 & 15]; x = shift_noise(x, group, c->narrow); }
                    int now = sum * step + offset * (bit - (int)(x & 1)), more = now - was; bit = x & 1; was = now;
                    a[0] += more * left; a[1] += more * right;
                }
                a[0] -= was * left; a[1] -= was * right;
                t += samples * SOUND_STEP; set(s, c, from + samples * SOUND_STEP, bit * c->volume);
            }
        }
        for (; !before(time, t); t += step) { x = shift_noise(x, 1, c->narrow); int l = x & 1 ? c->volume : 0; if (l != c->level) set(s, c, t, l); }
        c->state = x;
    }
    c->count = (c->count + n) & 0x3FFF; c->next += n * d;
}

static void run_channel(sound_t *s, int i, uint32_t time) {
    channel_t *c = &s->channel[i];
    if (i < 2) run_square(s, c, time); else if (i == 2) run_wave(s, c, time); else run_noise(s, c, time);
}
static void show(sound_t *s) {
    s->regs[R52] = s->on << 7 | 0x70 | s->channel[0].active | s->channel[1].active << 1 | s->channel[2].active << 2 | s->channel[3].active << 3;
}
// On a Color the steps of a square stand still without a sound
static void rest(sound_t *s, int i, uint32_t time) { channel_t *c = &s->channel[i]; if (s->color && i < 2 && c->active) { c->running = false; c->fresh = c->next == time + c->period * 2; c->left = c->next - time - 1; c->delay = before(time, c->settled) ? c->settled - time : 0; } }
static void stop(sound_t *s, int i, uint32_t time) { channel_t *c = &s->channel[i]; run_channel(s, i, time); rest(s, i, time); c->active = false; set(s, c, time, 0); show(s); }
static int envelope(sound_t *s, int i) { return s->regs[i * 5 + 2]; }
static void set_volume(sound_t *s, int i, uint32_t time, int volume) {
    channel_t *c = &s->channel[i]; run_channel(s, i, time); c->volume = volume & 15;
    if (s->color && i < 2) c->bit = duties[s->regs[i * 5 + 1] >> 6] >> c->index & 1;
    if (c->active && !c->quiet) set(s, c, time, (i == 3 ? c->state & 1 : c->bit) * c->volume);
}

static void sweep(sound_t *s, uint32_t time) {
    int reg = s->regs[R10], shift = reg & 7; channel_t *c = s->channel;
    if (!(reg & 0x70) || s->sweep != 7) return;
    s->sweep = (reg >> 4 & 7) ^ 7;
    if (shift) {
        int by = s->shadow >> shift;
        // Right after a trigger the sum is not there yet, only the part to add
        run_channel(s, 0, time); s->shadow = before(time, s->ready) ? by + !!(reg & 8) : (s->shadow + (reg & 8 ? -by : by)) & 0x7FF; c->period = 2048 - s->shadow;
    } else s->shadow = 2048 - c->period;
    s->sweep_down = reg & 8;
    if (!(reg & 8) && s->shadow + (s->shadow >> shift) > 0x7FF && c->active) stop(s, 0, time);
}

static void first_half(sound_t *s, uint32_t time) {
    if (!s->on) return;
    if (s->skip == 2) { s->skip = 1; return; }
    if (s->skip) s->skip = 0; else s->divider++;
    for (int i = 0; i < 4; i++) {
        channel_t *c = &s->channel[i]; if (i == 2) continue;
        if ((s->divider & 7) == 7 && !c->tick) c->countdown = (c->countdown - 1) & 7;
        if (!c->tick) continue;
        c->tick = false; c->stopped |= c->last_tick; int e = envelope(s, i);
        if (!c->stopped && e & 7) set_volume(s, i, time, c->volume + (e & 8 ? 1 : -1));
    }
    if (s->divider & 1) for (int i = 0; i < 4; i++) { channel_t *c = &s->channel[i]; if (c->timed && c->length && !--c->length) stop(s, i, time); }
    if ((s->divider & 3) == 3) { s->sweep = (s->sweep + 1) & 7; sweep(s, time); }
}
static void second_half(sound_t *s) {
    if (s->on) for (int i = 0; i < 4; i++) {
        channel_t *c = &s->channel[i]; if (i == 2 || !c->active || c->countdown) continue;
        int e = envelope(s, i); c->countdown = e & 7;
        if (c->countdown && !c->tick) { c->tick = true; c->last_tick = c->volume == (e & 8 ? 15 : 0); }
        else if (!c->countdown && c->tick) { c->tick = false; c->stopped |= c->last_tick; }
    }
}
// If nobody collects the sound, the oldest part is thrown away before the changes run out of room
static void make_room(sound_t *s, uint32_t time) {
    enum { MOST = SOUND_ROOM - 100 }; static int16_t lost[MOST * 2] __attribute__((aligned(4)));
    while ((int32_t)(time - s->start) > MOST * SOUND_STEP) sound_mix(s, s->start + MOST * SOUND_STEP, lost);
}
void sound_run(sound_t *s, uint32_t time) {
    make_room(s, time);
    for (; !before(time, s->event); s->event += 2048) { s->high = !s->high; if (s->high) second_half(s); else first_half(s, s->event); }
}
void sound_div(sound_t *s, uint32_t time) {
    sound_run(s, time - 1); if (s->high) first_half(s, time);
    s->high = false; s->event = time + 2048;
}

// How long the noise waits after a trigger. Measured by the authors of SameBoy, phase: where the clock of four stands
static int noise_wait(sound_t *s, channel_t *c, bool ran, int left, int phase) {
    int d = s->regs[0x12] & 7, shift = s->regs[0x12] >> 4; bool active = c->active;
    c->state = 0;
    if (d > 1 && left == 1) c->count++;
    else if (left == 2 && !phase && active) {
        if (d == 1) { bool low = !(c->count >> shift & 1); c->count++; if (low && c->count >> shift & 1) c->state = push_noise(0, 1, c->narrow); }
        if (d == 0) d = 8;
    }
    c->count &= 0x3FFF;
    int wait = d * 4 + 6;
    if (phase & 1) {
        if (!d) wait += ran ? -1 : 1;
        else if (phase & 2) wait += d == 1 && !active ? 1 : -3;
        else wait -= d == 1 && active ? 5 : 1;
    } else if (d) {
        if (phase & 2) wait -= 2; else if (d > 1 || (active && !shift)) wait -= 4;
    }
    if (d > 1) { if (!c->dac && !phase) wait += 4; }
    else if (ran && !active && !phase) wait += d ? -4 : c->was_off ? 28 : 0;
    c->was_off = !c->dac;
    return wait;
}
// A new speed for the noise. The first Game Boy sees FF in between, and each time its clock may step.
static bool noise_bit(channel_t *c, int shift) { return shift < 14 && c->count >> shift & 1; }
static int noise_in(unsigned x) { return ~(x ^ x >> 1) & 1; }
static void noise_speed(sound_t *s, channel_t *c, int from, int to) {
    if (s->color) { if (from != to && !noise_bit(c, from) && noise_bit(c, to)) c->state = push_noise(c->state, noise_in(c->state), c->narrow); return; }
    unsigned x = c->state; int latch = c->stale ? c->latch : noise_bit(c, from) ? x >> 14 & 1 : noise_in(x);
    if (from != 15) {
        bool old = noise_bit(c, from), middle = noise_bit(c, from | 8);
        if (old && !middle) latch = noise_in(x);
        if (!old && middle) x = push_noise(x, latch, true);
        if (middle) latch = noise_in(x);
    }
    if (to != 15) {
        bool middle = to < 8 && noise_bit(c, 7), new = noise_bit(c, to);
        if (new) {
            x = push_noise(x, latch, true);
            if (to <= 2 && middle && !(c->count & 8)) { x = push_noise(x, noise_in(x), c->narrow); x = c->narrow ? (x & ~0x4040) | (x & 0x2020) << 1 : (x & ~0x4000) | (x & 0x2000) << 1; }
        } else if (middle) x = push_noise(x, latch, c->narrow);
        else if (to <= 2 && c->count & 8) x = push_noise(x, noise_in(x), c->narrow);
        if (middle && !new) latch = noise_in(x);
    }
    c->state = x; c->latch = latch; c->stale = !noise_bit(c, to) && latch != noise_in(x);
}

static void trigger(sound_t *s, int i, uint32_t time) {
    channel_t *c = &s->channel[i]; bool was = c->active; int half = 1 ^ ((time - s->turned_on) & 1);
    if (i == 2) {
        c->running = c->active = c->dac; c->index = 0;
        if (c->dac) set(s, c, time, wave_level(c));
        c->next = time + c->period + 3;
    } else {
        int e = envelope(s, i); c->tick = c->stopped = false; c->countdown = e & 7;
        if (i < 2) {
            bool more = false;
            if (s->color) {     // A step at once unless the counter stands in its upper half
                bool just = was && c->next == time + c->period * 2;
                int left = was ? (int)(c->next - time) - 2 : c->left, delay = !was ? c->delay : before(time, c->settled) ? c->settled - time : 0;
                more = !just && !(s->regs[i * 5 + 4] & 4) && !((left - delay) / 2 & 0x400);
                if (more) { c->index = (c->index + 1) & 7; if (was) c->quiet = false; }
            }
            c->settled = time + (was ? 4 : 6) - half;
            c->next = c->settled + c->period * 2 - 1; c->single = true; c->running = c->dac;
            if (!c->dac) { c->left = c->next - time - 1; c->delay = c->settled - time; }
            c->volume = e >> 4; if (was) set_volume(s, i, time, c->volume);
            if (!was && c->dac) { c->quiet = !more; set(s, c, time, 0); }
        } else {
            bool ran = c->running;
            // The first Game Boy waits for its clock of four
            int phase = (time - s->turned_on) & 3, late = phase && !s->color ? 6 : 0; run_noise(s, c, time + late); if (late) phase = 0;
            c->next = time + late + noise_wait(s, c, ran, ran ? c->next - time - late : c->left, phase); c->running = true; c->volume = e >> 4;
            c->latch = 0; c->stale = !s->color && !noise_bit(c, s->regs[0x12] >> 4) && !c->state;
            set(s, c, time + late, 0);
        }
        c->active = c->dac;
    }
    if (!c->length) { c->length = i == 2 ? 256 : 64; c->timed = false; }
    if (i) return;
    int reg = s->regs[R10]; s->shadow = 2048 - c->period; s->sweep = (reg >> 4 & 7) ^ 7; s->sweep_down = false;
    if (reg & 7) { s->ready = time + ((reg & 7) + 2 + !was) * 2; s->sweep_down = reg & 8; if (!(reg & 8) && s->shadow + (s->shadow >> (reg & 7)) > 0x7FF && c->active) stop(s, 0, time); }
}

static void power(sound_t *s, uint32_t time, bool on) {
    if (on == s->on) return;
    uint16_t lengths[4];
    for (int i = 0; i < 4; i++) { channel_t *c = &s->channel[i]; run_channel(s, i, time); lengths[i] = c->length; c->dac = false; set(s, c, time, 0); }
    if (!on) memset(s->regs, 0, R52);
    memset(s->channel, 0, sizeof s->channel);
    for (int i = 0; i < 4; i++) { channel_t *c = &s->channel[i]; c->period = 2048; c->divisor = 2; c->shift = 4; c->left = 0xFFFF; if (!s->color) c->length = lengths[i]; }
    s->on = on; s->divider = s->skip = 0; s->sweep = 0; s->shadow = 0; s->sweep_down = false;
    if (on) { s->turned_on = time; if (s->high) { s->skip = 2; s->divider = 1; } }
}

// A new volume while the channel plays moves the level at once.
static void write_envelope(sound_t *s, int i, uint32_t time, int value) {
    channel_t *c = &s->channel[i]; int volume = c->volume, old = envelope(s, i);
    for (int part = s->color; part < 2; part++) {     // The first Game Boy sees FF in between
        int to = part ? value : 0xFF, from = part && !s->color ? 0xFF : old;
        if (c->tick) c->countdown = to & 7;
        bool step = (to & 7 && !(from & 7) && !c->stopped) || ((to & 15) == 8 && (from & 15) == 8 && !c->stopped);
        if ((to ^ from) & 8) {
            if (to & 8) { volume = (!(from & 7) && !c->stopped ? volume ^ 15 : 14 - volume) & 15; step = false; }
            else volume = (16 - volume) & 15;
        }
        if (step) volume = (volume + (to & 8 ? 1 : -1)) & 15;
        else if (!(to & 7) && c->tick) { c->tick = false; c->stopped |= c->last_tick; }
    }
    set_volume(s, i, time, volume);
}

void sound_write(sound_t *s, uint32_t time, int addr, int value) {
    int r = addr - 0xFF10, i = r / 5; channel_t *c = &s->channel[i & 3];
    sound_run(s, time - 1);     // The clock of the envelopes comes after a write in the same cycle
    if (r >= WAVE) {
        c = &s->channel[2]; run_wave(s, c, time);
        if (c->active) { if (!s->color && c->next != time + c->period) return; r = WAVE + c->index / 2; }
        s->regs[r] = value; return;
    }
    if (r > R52) return;
    if (r == R52) { power(s, time, value & 0x80); show(s); return; }
    if (!s->on && (s->color || i > 3 || r % 5 != 1)) return;
    if (i > 3) {
        for (int k = 0; k < 4; k++) run_channel(s, k, time);
        s->regs[r] = value; int volumes = s->regs[0x14], sides = s->regs[0x15];
        for (int k = 0; k < 4; k++) {
            c = &s->channel[k];
            c->gain[0] = sides >> (4 + k) & 1 ? (volumes >> 4 & 7) + 1 : 0; c->gain[1] = sides >> k & 1 ? (volumes & 7) + 1 : 0;
            set(s, c, time, c->level);
        }
        return;
    }
    run_channel(s, i, time);
    switch (r % 5) {
    case 0:
        if (i == 0) { bool wrong = s->sweep_down && !(value & 8); s->regs[r] = value; if (wrong && c->active) stop(s, 0, time); sweep(s, time); }
        if (i == 2) { s->regs[r] = value; if (!(value & 0x80)) { c->active = c->running = false; } c->dac = value & 0x80; set(s, c, time, c->level); show(s); }
        break;
    case 1:
        c->length = i == 2 ? 256 - value : 64 - (value & 63);
        if (s->on) s->regs[r] = value; else s->regs[r] = value & 63;
        if (i < 2) c->single = true;
        break;
    case 2:
        if (i == 2) { s->regs[r] = value; c->shift = (uint8_t[]){ 4, 0, 1, 2 }[value >> 5 & 3]; if (c->active) set(s, c, time, wave_level(c)); break; }
        if (!(value & 0xF8)) { 
            rest(s, i, time);
            if (i == 3 && c->active && s->regs[0x12] & 7) { c->left = c->next - time; if (c->left <= 2) c->count = (c->count + 1) & 0x3FFF; c->running = false; }
            else if (i < 3 || !s->color) c->running = false;
            c->active = c->dac = false; s->regs[r] = value; set(s, c, time, c->level); show(s); break; }     // The level stays for when it goes on again
        if (c->active) write_envelope(s, i, time, value);
        s->regs[r] = value; c->dac = true; set(s, c, time, c->level);
        break;
    case 3:
        if (i == 3) {
            c->narrow = value & 8; int old = c->divisor, d = (value & 7) * 4; if (!d) d = 2;
            int a = s->regs[r] >> 4, b = value >> 4; s->regs[r] = value;
            if (c->running && c->next == time + old) c->next = time + d + (d == 2 ? 0 : (uint8_t[]){ 2, 1, s->color ? 0 : 4, 3 }[(time - s->turned_on) & 3]);
            c->divisor = d;
            if (c->running && a != b) { noise_speed(s, c, a, b); if (c->active) set(s, c, time, c->state & 1 ? c->volume : 0); }
            break;
        }
        // fall through
    case 4: {
        if (i < 3) {
            bool just = c->running && c->next == time + c->period * (i == 2 ? 1 : 2);
            int f = r % 5 == 3 ? ((2048 - c->period) & 0x700) | value : ((2048 - c->period) & 0xFF) | (value & 7) << 8;
            c->period = 2048 - f; if (just && i < 2) c->next = time + c->period * 2;
            if (!c->running && c->fresh) c->left = c->period * 2 - 1;
        }
        s->regs[r] = value; if (r % 5 == 3) break;
        if (value & 0x80) trigger(s, i, time);
        if (value & 0x40 && !c->timed && s->divider & 1 && c->length && !--c->length) {
            if (value & 0x80) c->length = i == 2 ? 255 : 63; else stop(s, i, time);
        }
        c->timed = value & 0x40; show(s);
    } }
}

void sound_start(sound_t *s, uint32_t time, bool color) {
    memset(s, 0, sizeof *s); s->start = s->turned_on = time; s->color = color; s->event = time + 2048;
    for (int i = 0; i < 4; i++) { s->channel[i].period = 2048; s->channel[i].divisor = 2; s->channel[i].shift = 4; s->channel[i].left = 0xFFFF; }
    show(s);
}

void sound_finish(sound_t *s, uint32_t time) { sound_run(s, time); for (int i = 0; i < 4; i++) run_channel(s, i, time); }

int sound_mix(sound_t *s, uint32_t time, int16_t *out) {
    sound_finish(s, time);
    int n = (time - s->start) / SOUND_STEP & ~1, left = s->sum[0], right = s->sum[1], drift_left = s->drift[0], drift_right = s->drift[1];
    uint32_t *to = (uint32_t *)out;
    for (int32_t *step = s->steps[0], *end = s->steps[n]; step != end; step += 2) {
        left += step[0]; right += step[1];
        // The capacitors at the outputs take the constant part away
        int l = left - (drift_left >> 8), r = right - (drift_right >> 8);
        drift_left += l + (l >> 2) + (l >> 3); drift_right += r + (r >> 2) + (r >> 3);
        if (__builtin_expect((unsigned)(l + 32768) > 65535, 0)) l = l < 0 ? -32768 : 32767;
        if (__builtin_expect((unsigned)(r + 32768) > 65535, 0)) r = r < 0 ? -32768 : 32767;
        *to++ = (uint32_t)l << 16 | (r & 0xFFFF);
    }
    s->sum[0] = left; s->sum[1] = right; s->drift[0] = drift_left; s->drift[1] = drift_right;
    int32_t rest[3][2]; memcpy(rest, s->steps[n], sizeof rest);
    memset(s->steps, 0, (n + 3) * sizeof s->steps[0]); memcpy(s->steps[0], rest, sizeof rest);
    s->start += n * SOUND_STEP;
    return n;
}
