// Run only inside the isolated fixture directory on ARM64 Android.
#include <stdint.h>
extern void *dlopen(const char *, int), *dlsym(void *, const char *);
extern char *dlerror(void);
extern int dprintf(int, const char *, ...);
extern void _exit(int) __attribute__((noreturn));
typedef uintptr_t (*Probe)(uintptr_t, unsigned);
static void *lookup(const char *lib, const char *symbol) {
    void *handle = dlopen(lib, 2);
    void *fn = handle ? dlsym(handle, symbol) : 0;
    if (!fn) { dprintf(2, "%s: %s\n", lib, dlerror()); _exit(2); }
    return fn;
}
void _start(void) {
    void (*run)(void) = lookup("./libliteralfix.so", "late_load");
    run(); // No targets loaded yet.
    Probe c = lookup("./libchroma.so", "probe");
    Probe n = lookup("./libnoodleextensions.so", "probe");
    if (c(0x72cac88b28, 0x1c8b9c08) != 0x73cab9fea8 ||
        n(0x72cc161338, 0x1cc99b98) != 0x73cc0f46a8) _exit(3);
    dprintf(1, "Both original crash addresses reproduced\n");
    run();
    run(); // Check repeat calls.
    for (int i = -262144; i < 262144; ++i) {
        unsigned ins = 0x1c000008u | (((unsigned)i & 0x7ffffu) << 5);
        uintptr_t base = 0x72cac88b28;
        if (c(base, ins) != base + i*4 || n(base, ins) != base + i*4) {
            dprintf(2, "FAIL at offset %d\n", i*4);
            _exit(4);
        }
    }
    dprintf(1, "PASS: 524288 offsets per target\n");
    _exit(0);
}
