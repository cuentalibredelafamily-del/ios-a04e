// A04e first-stage test payload.
// Reads the framebuffer base from the FDT that LK passes in x0 and fills the
// panel with a solid colour. Seeing the colour means our code ran on the phone.

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long u64;

#define FDT_MAGIC 0xd00dfeedu
#define FB_FALLBACK 0x5e605000ull
#define FB_WIDTH 736u
#define FB_HEIGHT 1600u
#define FB_COLOR 0xFF00FF00u /* ARGB8888: green */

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
    const u8 *p = base + be32(base + 8);   // structure block
    const u8 *strings = base + be32(base + 12);
    int depth = 0, chosen = -1;
    u32 lo = 0, hi = 0;

    for (;;) {
        u32 tok = be32(p);
        p += 4;
        if (tok == 1) {                    // FDT_BEGIN_NODE
            const char *name = (const char *)p;
            u32 n = 0;
            while (name[n])
                n++;
            p += (n + 1 + 3) & ~3u;
            depth++;
            if (str_eq(name, "chosen"))
                chosen = depth;
        } else if (tok == 2) {              // FDT_END_NODE
            depth--;
            if (chosen >= 0 && depth < chosen)
                chosen = -1;
        } else if (tok == 3) {              // FDT_PROP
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
        } else if (tok == 4) {              // FDT_NOP
            continue;
        } else {                           // FDT_END
            break;
        }
    }
    return ((u64)hi << 32) | lo;
}

void boot_main(const void *fdt)
{
    u64 base = fdt_fb_base(fdt);
    if (!base)
        base = FB_FALLBACK;

    volatile u32 *fb = (volatile u32 *)base;
    for (u64 i = 0; i < (u64)FB_WIDTH * FB_HEIGHT; i++)
        fb[i] = FB_COLOR;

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
