// A04e first-stage diagnostic payload.
// Paints the framebuffer, writes a marker to the tail of `expdb`, clears the
// recovery BCB in `misc` and resets the phone, so the next boot goes back to
// Android and the marker can be read later from a rooted shell (TWRP).

#include "msdc.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long u64;

#define FDT_MAGIC 0xd00dfeedu
#define FB_FALLBACK 0x5e605000ull
#define FB_WIDTH 736u
#define FB_HEIGHT 1600u
#define FB_COLOR 0xFF00FF00u /* ARGB8888 green */

#define MSDC0 ((volatile unsigned char *)MSDC0_BASE)

/* From the A04e PIT (backup/a04e.pit, 2026-12-23, firmware A042MUBSIEZH1):
 *   expdb  start LBA 407552, 40960 sectors  -> marker at end - 8
 *   misc   start LBA 406528, 1024 sectors   -> BCB at offset 0
 */
#define EXPDB_MARK_LBA 448504ull
#define MISC_LBA 406528ull
#define MISC_CLEAR_SECTORS 8u

#define TOPRGU_WDT_SWRST 0x10007014u
#define TOPRGU_WDT_SWRST_KEY 0x1209u

static u32 be32(const void *p)
{
    return __builtin_bswap32(*(const volatile u32 *)p);
}

static int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static u64 fdt_fb_base(const void *fdt)
{
    const u8 *base = (const u8 *)fdt;
    if (!base || be32(base) != FDT_MAGIC)
        return 0;
    const u8 *p = base + be32(base + 8);
    const u8 *strings = base + be32(base + 12);
    int depth = 0, chosen = -1;
    u32 lo = 0, hi = 0;

    for (;;) {
        u32 tok = be32(p);
        p += 4;
        if (tok == 1) {
            const char *name = (const char *)p;
            u32 n = 0;
            while (name[n])
                n++;
            p += (n + 1 + 3) & ~3u;
            depth++;
            if (str_eq(name, "chosen"))
                chosen = depth;
        } else if (tok == 2) {
            depth--;
            if (chosen >= 0 && depth < chosen)
                chosen = -1;
        } else if (tok == 3) {
            u32 len = be32(p);
            p += 4;
            u32 nameoff = be32(p);
            p += 4;
            if (chosen > 0 && depth == chosen) {
                const char *pn = (const char *)(strings + nameoff);
                if (len == 4 && str_eq(pn, "atag,videolfb-fb_base_l"))
                    lo = be32(p);
                if (len == 4 && str_eq(pn, "atag,videolfb-fb_base_h"))
                    hi = be32(p);
            }
            p += (len + 3) & ~3u;
        } else if (tok == 4) {
            continue;
        } else {
            break;
        }
    }
    return ((u64)hi << 32) | lo;
}

static void fill_screen(u64 base)
{
    volatile u32 *fb = (volatile u32 *)base;
    for (u64 i = 0; i < (u64)FB_WIDTH * FB_HEIGHT; i++)
        fb[i] = FB_COLOR;
}

static void clear_words(u32 *buf, unsigned words)
{
    for (unsigned i = 0; i < words; i++)
        buf[i] = 0;
}

void boot_main(const void *fdt)
{
    static u32 block[128] __attribute__((aligned(64)));

    u64 fb = fdt_fb_base(fdt);
    if (!fb)
        fb = FB_FALLBACK;
    fill_screen(fb);

    int msdc_ok = msdc_bring_up(MSDC0) == 0;
    int misc_ok = 0, marker_ok = 0;

    if (msdc_ok) {
        /* Clear the recovery BCB so the next boot returns to Android. */
        clear_words(block, 128);
        misc_ok = msdc_write(MSDC0, MISC_LBA, MISC_CLEAR_SECTORS, block) == 0;

        /* Marker at the tail of expdb. */
        clear_words(block, 128);
        ((u8 *)block)[0] = 'A'; ((u8 *)block)[1] = '0'; ((u8 *)block)[2] = '4';
        ((u8 *)block)[3] = 'E'; ((u8 *)block)[4] = 'B'; ((u8 *)block)[5] = 'O';
        ((u8 *)block)[6] = 'O'; ((u8 *)block)[7] = 'T';
        block[2] = 1;              /* version */
        block[3] = (u32)fb;        /* fb base low */
        block[4] = (u32)(fb >> 32);/* fb base high */
        const char msg[] = "A04e payload ran: fb painted, expdb marker written";
        for (unsigned i = 0; msg[i]; i++)
            ((u8 *)block)[24 + i] = (u8)msg[i];
        marker_ok = msdc_write(MSDC0, EXPDB_MARK_LBA, 1, block) == 0;
    }

    /* Reset through TopRGU (same register as the G510 MT6765 reference). */
    (void)misc_ok;
    (void)marker_ok;
    *(volatile u32 *)TOPRGU_WDT_SWRST = TOPRGU_WDT_SWRST_KEY;

    for (;;)
        __asm__ volatile("wfe");
}

// The compiler may emit calls to these even in freestanding code.
void *memset(void *d, int c, u64 n)
{
    u8 *p = d;
    while (n--)
        *p++ = (u8)c;
    return d;
}

void *memcpy(void *d, const void *s, u64 n)
{
    u8 *a = d;
    const u8 *b = s;
    while (n--)
        *a++ = *b++;
    return d;
}
