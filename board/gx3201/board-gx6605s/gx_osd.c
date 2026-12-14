/* gx_osd.c — bring up the GX6605s VPU OSD plane and paint a 1080p test pattern
 * on top of the already-running 1080p60 video output (gx_vpu + gx_hdmi_tx, DVI).
 *
 * Readable port of xboot's gx6605s-osd.c (gx6605s_osd_hwinit; SPDX MIT,
 * Sanpe <sanpeqf@gmail.com>). The gx6605s OSD is region/header based: a 7-word
 * descriptor in DRAM (pointed to by OSD_FIRST_HEAD_PTR) carries the layer
 * geometry/format and the framebuffer address. The OSD DMA reads both the
 * descriptor and the framebuffer by PHYSICAL address.
 *
 * Entry: gx_osd_show_1080p(), called from board_late_init AFTER
 * gx_vpu_1080p60_init().
 */

typedef unsigned int   u32;
typedef unsigned char  u8;

extern void gx_flush_cache_data(void);

/* ---- VPU OSD MMIO (VPU base 0xA4800000) ---- */
#define OSD_CTRL            0xA4800090u
#define OSD_FIRST_HEAD_PTR  0xA4800094u
#define OSD_VIEW_SIZE       0xA4800098u
#define OSD_ZOOM            0xA480009Cu
#define OSD_POSITION        0xA48000ACu
#define VPU_SYS_PARA        0xA48000E8u
#define VPU_BUFF_CTRL2      0xA48000F0u   /* xboot OFFSET+0xf0; +0xec is BUFF_CTRL1 */

#define OSD_CTRL_EN                 (1u << 0)
#define OSD_CTRL_ZOOM_MODE_EN_IPS   (1u << 25)
#define OSD_CTRL_ANTI_FLICKER_CBCR  (1u << 31)

/* ---- display geometry (matches gx_vpu_1080p60_init) ---- */
#define XRES  1920u
#define YRES  1080u

/* ---- DRAM buffers. Region 0x90000000..0x90C00000 is free in the loader
 * (heap starts at 0x90C00000). CPU writes use the cached alias; the OSD DMA is
 * handed the PHYSICAL address. phys = (0x80000000 + cached) truncated to 32
 * bits, exactly as gx_vpu.c computes the SVPU buffer address.
 *   FB   cached 0x90200000  -> phys 0x10200000  (1920*1080*4 = 0x7E9000, ends 0x909E9000)
 *   RGN  cached 0x90100000  -> phys 0x10100000
 * gx_flush_cache_data() is a no-op in this loader (its flash/serial DMA into
 * DRAM works without explicit flushes, so cached writes reach DRAM); it is
 * called anyway to document intent. If a HW test shows stale/garbage pixels,
 * change FB_CACHED/RGN_CACHED to the uncached alias (0xA0000000 | phys =
 * 0xB0200000 / 0xB0100000), which needs no flush. */
#define FB_CACHED   0x90200000u
#define RGN_CACHED  0x90100000u
#define FB_PHYS     (0x80000000u + FB_CACHED)   /* -> 0x10200000 */
#define RGN_PHYS    (0x80000000u + RGN_CACHED)  /* -> 0x10100000 */

static inline u32  rd(u32 a)                    { return *(volatile u32 *)a; }
static inline void wr(u32 a, u32 v)             { *(volatile u32 *)a = v; }
static inline void msk(u32 a, u32 clr, u32 set) { wr(a, (rd(a) & ~clr) | set); }

/* Test-pattern colors, written as little-endian u32 0xAARRGGBB (ARGB8888).
 * The OSD's native 32-bit layout is RGBA8888 (0xRRGGBBAA), so the region CTRL
 * sets ARGB_CONVERT; without it every channel lands one byte off (HW-verified
 * 2026-12-14: R read as 0, G<-R, B<-G). Alpha is ignored (GLOBAL_ALPHA_EN). */
#define C_WHITE   0x00FFFFFFu
#define C_YELLOW  0x00FFFF00u
#define C_CYAN    0x0000FFFFu
#define C_GREEN   0x0000FF00u
#define C_MAGENTA 0x00FF00FFu
#define C_RED     0x00FF0000u
#define C_BLUE    0x000000FFu
#define C_BLACK   0x00000000u
#define C_BORDER  0x00808080u   /* grey frame */

void gx_osd_show_1080p(void)
{
    volatile u32 *fb  = (volatile u32 *)FB_CACHED;
    volatile u32 *rgn = (volatile u32 *)RGN_CACHED;
    static const u32 bars[8] = {
        C_WHITE, C_YELLOW, C_CYAN, C_GREEN, C_MAGENTA, C_RED, C_BLUE, C_BLACK
    };
    static u32 rowcolor[XRES];           /* per-column bar color, computed once (avoids per-pixel divide) */
    u32 x, y, px, b;
    int i;

    for (x = 0; x < XRES; x++) {
        b = x / (XRES / 8u);             /* 8 bars of 240px */
        if (b > 7u) b = 7u;
        rowcolor[x] = bars[b];
    }

    /* --- paint the test pattern --- */
    for (y = 0; y < YRES; y++) {
        for (x = 0; x < XRES; x++) {
            if (x < 64u && y < 64u)
                px = C_RED;              /* top-left corner marker: pixel (0,0) = red */
            else if (x < 8u || x >= XRES - 8u || y < 8u || y >= YRES - 8u)
                px = C_BORDER;           /* 8px frame */
            else
                px = rowcolor[x];
            fb[y * XRES + x] = px;
        }
    }

    /* --- build the OSD region descriptor in DRAM (byteseq ABCD_EFGH => no swap) --- */
    /* CTRL: COLOR_MODE 7 (true color) <<10 | MIX_WEIGHT 0x7f<<16 | GLOBAL_ALPHA_EN (bit23)
     *       | TRUE_COLOR_MODE 0 (RGBA8888) <<24 | ARGB_CONVERT (bit26).
     * Same as the vendor SDK (gx3201_vpu_layer.c) for GX_COLOR_FMT_ARGB8888.
     * xboot's 0x01FF1C00 (TRUE_COLOR_MODE 1, no convert) shifts colors by a byte here. */
    rgn[0] = 0x04FF1C00u;
    rgn[1] = 0x00000000u;                /* CLUT_PTR (unused for true color) */
    rgn[2] = ((XRES - 1u) << 16);        /* WIDTH:  left 0, right (xres-1)<<16  = 0x077F0000 */
    rgn[3] = ((YRES - 1u) << 16);        /* HIGHT:  top 0,  bottom (yres-1)<<16 = 0x04370000 */
    rgn[4] = FB_PHYS;                    /* FBADDR (physical) */
    rgn[5] = RGN_PHYS;                   /* NEXT_PTR = self (LIST_END stops traversal) */
    rgn[6] = 0x80000000u | XRES;         /* ALPHA:  LIST_END(bit31) | baseline = xres (0x80000780) */

    /* --- OSD MMIO setup (replicates gx6605s_osd_hwinit for bpp=32 / RGB888) --- */
    /* VPU byte-sequence = ABCD_EFGH(3): bit28 clr; bits22-20 = 3; bits14-12 = 3 */
    msk(VPU_SYS_PARA, (1u << 28), 0);
    msk(VPU_SYS_PARA, (0x7u << 20) | 1u, (3u << 20));
    msk(VPU_SYS_PARA, (0x7u << 12), (3u << 12));

    /* buffer request length (bits10-0) = clamp(xres*bpp/8/4/128*128, 128, 896) = 896 */
    msk(VPU_BUFF_CTRL2, 0x7FFu, 896u);

    wr(OSD_POSITION, 0u);
    msk(OSD_CTRL, OSD_CTRL_ANTI_FLICKER_CBCR, OSD_CTRL_ZOOM_MODE_EN_IPS);
    wr(OSD_VIEW_SIZE, (YRES << 16) | XRES);   /* 0x04380780 */
    wr(OSD_ZOOM, 0x10001000u);                /* 1:1, no scale */
    wr(OSD_FIRST_HEAD_PTR, RGN_PHYS);

    /* make the framebuffer + descriptor visible to the OSD DMA (see note above) */
    gx_flush_cache_data();

    /* enable the OSD layer (bounded; never an unbounded HW poll) */
    for (i = 0; i < 16; i++) {
        if (rd(OSD_CTRL) & OSD_CTRL_EN)
            break;
        msk(OSD_CTRL, 0, OSD_CTRL_EN);
    }
}
