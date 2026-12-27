// Runs the SM83 single-step tests from a file.
#include <libdragon.h>
#include "gb.h"
#include "tests.h"

static FILE *file;
static bool tests_read(void *to, int size) { return fread(to, 1, size, file) == size; }

int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    file = fopen("rom:/sm83.bin", "rb"); uint32_t result[5];
    tests_run(result);
    while (1) {}
}
