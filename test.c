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
    struct Case {
        const char *library;
        uintptr_t pc;
        unsigned instruction;
        uintptr_t expected;
    } cases[] = {
        {"./libchroma.so", 0x72cac88b28, 0x1c8b9c08, 0x72cab9fea8},
        {"./libnoodleextensions.so", 0x72cc161338, 0x1cc99b98, 0x72cc0f46a8},
        {"./libreplay.so", 0x72cc24d280, 0x18c85114, 0x72cc1ddca0},
        {"./libcustommodels.so", 0x711ad39338, 0x58af9cb0, 0x711ac986cc},
        {"./libplaylistcore.so", 0x72e79ffaf0, 0x18b43c64, 0x72e796827c},
        {"./libplaylistcore.so", 0x72e7639af0, 0x18f01c64, 0x72e7619e7c},
    };
    enum { count = sizeof cases / sizeof *cases };
    Probe probes[count];
    for (unsigned i = 0; i < count; ++i) {
        const struct Case *c = &cases[i];
        probes[i] = lookup(c->library, "probe");
        if (probes[i](c->pc, c->instruction) != c->expected + (1ULL << 32)) {
            dprintf(2, "%s did not reproduce the original crash address\n", c->library);
            _exit(3);
        }
    }
    dprintf(1, "Reproduced all six original crash addresses\n");
    run();
    run(); // Check repeat calls.
    for (unsigned j = 0; j < count; ++j) {
        const struct Case *c = &cases[j];
        if (probes[j](c->pc, c->instruction) != c->expected) {
            dprintf(2, "%s still reads the wrong literal address\n", c->library);
            _exit(5);
        }
        for (int i = -262144; i < 262144; ++i) {
            unsigned ins = (c->instruction & ~0xffffe0u) | (((unsigned)i & 0x7ffffu) << 5);
            if (probes[j](c->pc, ins) != c->pc + i*4) {
                dprintf(2, "%s failed at offset %d\n", c->library, i*4);
                _exit(4);
            }
        }
    }
    dprintf(1, "PASS: 524288 offsets per target\n");
    _exit(0);
}
