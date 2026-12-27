// The SM83 single-step tests, packed by tests/pack.py. tests_read gives the next bytes.
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
static bool tests_read(void *to, int size);

static uint8_t flat[0x10010] __attribute__((aligned(16)));
static cpu_t cpu; static mem_t mem;
static int word(const uint8_t *p) { return p[0] << 8 | p[1]; }
// LDH goes to the I/O page directly, everything else through the table.
static void put(int a, uint8_t v) { flat[a] = v; if (a >= 0xFE00) mem.misc[a - 0xFE00] = v; }

static void tests_run(uint32_t *result) {
    static uint8_t head[16] __attribute__((aligned(16))); uint8_t *t;
    uint32_t good = 0, bad = 0, slow = 0, skipped = 0, files = 0;
    t = memalign(16, 0x40000);
    for (int i = 0; i < 16; i++) map_flat(&mem, i, flat + i * 0x1000);
    while (tests_read(head, 4) && (head[0] || head[1] || head[2] || head[3])) {
        int op = word(head), size = word(head + 2) * 4, wrong = 0, late = 0, n = 0, out = 0;
        if (!tests_read(t, size)) break;
        char first[160] = "";
        for (uint8_t *p = t; p < t + size && p[24]; n++) {
            uint8_t *in = p, *want = p + 12, *ram = p + 28; int len = p[25], len2 = p[26]; p = ram + (len + len2) * 3;
            bool io = word(in) >= 0xFE00 - 3;
            for (int i = 0; i < len + len2; i++) { int a = word(ram + i * 3); io |= (op & 0xED) == 0xE0 && (a >= 0xFE00 && a < 0xFF80); io |= (op & 0xED) == 0xE0 && a == 0xFFFF; }
            if (io) { out++; continue; }
            cpu_reset(&cpu);
            cpu.pc = word(in); cpu.sp = word(in + 2); memcpy(&cpu, in + 4, 8);
            for (int i = 0; i < len; i++) put(word(ram + i * 3), ram[i * 3 + 2]);
            for (int i = 0; i < 4; i++) flat[0x10000 + i] = flat[i];
            mem.page[0xD] = flat + (cpu.pc >= 0xF000 ? 0xF000 : 0xD000);   // Code at F000 is fetched from its mirror
            int took = cpu_run(&cpu, &mem, 1, 0);
            bool ok = cpu.pc == word(want) && cpu.sp == word(want + 2) && !memcmp(&cpu, want + 4, 8);
            for (int i = 0; i < len2; i++) {
                int a = word(ram + (len + i) * 3); uint8_t v = ram[(len + i) * 3 + 2];
                ok &= flat[a] == v || (a >= 0xFF80 && mem.misc[a - 0xFE00] == v);
            }
            if (!ok && !wrong++) sprintf(first, "test %d af %02x%02x want %02x%02x pc %04x want %04x sp %04x want %04x hl %02x%02x want %02x%02x", n, cpu.a, cpu.f, want[4], want[5], cpu.pc, word(want), cpu.sp, word(want + 2), cpu.h, cpu.l, want[10], want[11]);
            if (took != in[24] && !late++ && !*first) sprintf(first, "test %d cycles %d want %d", n, took, in[24]);
        }
        files++; bad += wrong; slow += late; skipped += out; good += n - out - wrong;
        if (wrong || late) debugf("SM83 %04x wrong %d cycles %d of %d, %s\n", op, wrong, late, n - out, first);
    }
    debugf("SM83 done files %lu good %lu bad %lu cycles %lu skipped %lu\n", files, good, bad, slow, skipped);
    result[0] = files; result[1] = good; result[2] = bad; result[3] = slow; result[4] = skipped;
    free(t);
}
