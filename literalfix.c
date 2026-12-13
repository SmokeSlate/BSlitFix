// Scotland2 early mod for the Quest 1.40.8_7379 releases only.
// Only the target libraries' private process mappings are touched.
#define _GNU_SOURCE
#include <stdint.h>
#include <stddef.h>
#ifdef BIONIC_ABI_ONLY
// Minimal arm64 Bionic declarations for the standalone LLVM build.
typedef struct {
    uint32_t p_type, p_flags;
    uint64_t p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align;
} Elf64_Phdr;
struct dl_phdr_info {
    uintptr_t dlpi_addr;
    const char *dlpi_name;
    const Elf64_Phdr *dlpi_phdr;
    uint16_t dlpi_phnum;
};
extern int dl_iterate_phdr(int (*)(struct dl_phdr_info *, size_t, void *), void *);
extern int __android_log_print(int, const char *, const char *, ...);
extern int getpagesize(void), mprotect(void *, size_t, int);
extern int memcmp(const void *, const void *, size_t), strcmp(const char *, const char *);
extern char *strrchr(const char *, int);
extern void *mmap(void *, size_t, int, int, int, long);
extern void *mremap(void *, size_t, size_t, int, ...);
extern void *memcpy(void *, const void *, size_t);
extern int munmap(void *, size_t);
#define MAP_PRIVATE 2
#define MAP_ANONYMOUS 32
#define MAP_FAILED ((void *)-1)
#define MREMAP_MAYMOVE 1
#define MREMAP_FIXED 2
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define PT_LOAD 1
#define PT_NOTE 4
#define PF_R 4
#define PF_X 1
#else
#include <link.h>
#include <android/log.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

#define EXPORT __attribute__((visibility("default")))
typedef struct { const char *id, *version; uint64_t tag; } ModInfo;
EXPORT void setup(ModInfo *info) {
    *info = (ModInfo){"LiteralFix", "0.1.0", 0};
}

typedef struct { const char *name; uintptr_t site; unsigned char build[20]; } Target;
static const Target targets[] = {
    {"libchroma.so", 0x333e88,
     {0xad,0xe0,0x25,0xac,0xf3,0x3c,0x57,0xa1,0x65,0xd6,0x72,0x28,0x87,0x89,0x6d,0x52,0xab,0x78,0x76,0xa8}},
    {"libnoodleextensions.so", 0x2a5554,
     {0x11,0x0e,0x32,0x10,0xcd,0x7e,0x2f,0x93,0x59,0xdd,0x88,0x34,0x51,0x33,0x4f,0x2a,0x4a,0x32,0x34,0xaa}}
};
static const uint32_t original[] = {
    0x13035f0c, 0xcb0b0268, 0x121e758c, 0xd342fd0f,
    0x8b130181, 0xeb01017f, 0x9b1c51e8, 0x5400008c
};
// ADD X1, X19, W12, SXTW. Preserve the signed literal offset after masking.
static const uint32_t corrected = 0x8b2cc261;

static int covered(const struct dl_phdr_info *obj, uint32_t type, uint32_t flags,
                   uintptr_t start, size_t length) {
    for (unsigned i = 0; i < obj->dlpi_phnum; ++i) {
        const Elf64_Phdr *p = &obj->dlpi_phdr[i];
        if (p->p_type == type && (type != PT_LOAD || p->p_flags == flags) &&
            p->p_vaddr <= start && p->p_filesz >= length &&
            start - p->p_vaddr <= p->p_filesz - length) return 1;
    }
    return 0;
}

static const char *apply(const struct dl_phdr_info *obj, const Target *t) {
    // Both supported ELF images have a GNU build ID note at VA 0x2d0.
    const uintptr_t note = 0x2d0;
    if (!covered(obj, PT_NOTE, 0, note, 36) ||
        !(covered(obj, PT_LOAD, PF_R | PF_X, note, 36) ||
          covered(obj, PT_LOAD, PF_R, note, 36)) ||
        memcmp((void *)(obj->dlpi_addr + note + 16), t->build, 20))
        return "skipped: different build";
    if (!covered(obj, PT_LOAD, PF_R | PF_X, t->site, sizeof original))
        return "skipped: no matching text";
    uint32_t *code = (uint32_t *)(obj->dlpi_addr + t->site);
    for (unsigned i = 0; i < sizeof original / sizeof *original; ++i)
        if (code[i] != original[i] && !(i == 4 && code[i] == corrected))
            return "skipped: unexpected code";
    if (code[4] == corrected) return "already fixed";

    size_t size = getpagesize();
    if (!size || (size & (size - 1))) return "skipped: page size";
    void *page = (void *)((uintptr_t)&code[4] & ~(size - 1));
    // Prepare the page off to the side. Do not remove execute permission from live code.
    void *copy = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (copy == MAP_FAILED) return "skipped: allocation failed";
    memcpy(copy, page, size);
    uint32_t *word = (uint32_t *)((uintptr_t)copy + ((uintptr_t)&code[4] - (uintptr_t)page));
    *word = corrected;
    if (mprotect(copy, size, PROT_READ | PROT_EXEC)) {
        munmap(copy, size);
        return "skipped: executable copy unavailable";
    }
    if (mremap(copy, size, size, MREMAP_MAYMOVE | MREMAP_FIXED, page) == MAP_FAILED) {
        munmap(copy, size);
        return "skipped: page replacement failed";
    }
    __asm__ volatile("dc cvau, %0\n dsb ish\n ic ivau, %0\n dsb ish\n isb"
                     :: "r"(&code[4]) : "memory");
    return "applied";
}

static int visit(struct dl_phdr_info *obj, size_t size, void *unused) {
    (void)size;
    (void)unused;
    if (!obj->dlpi_name) return 0;
    const char *slash = strrchr(obj->dlpi_name, '/');
    const char *name = slash ? slash + 1 : obj->dlpi_name;
    for (unsigned i = 0; i < sizeof targets / sizeof *targets; ++i) {
        if (!strcmp(name, targets[i].name)) {
            const char *status = apply(obj, &targets[i]);
            __android_log_print(4, "LiteralFix", "%s %s", name, status);
        }
    }
    return 0;
}

EXPORT void late_load(void) {
    __android_log_print(4, "LiteralFix", "Checking Chroma 2.10.3 and Noodle Extensions 1.6.3");
    dl_iterate_phdr(visit, NULL);
}
