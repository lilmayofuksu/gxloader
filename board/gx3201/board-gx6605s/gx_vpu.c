/* gx_vpu.c — GX6605s video-source bring-up for 1080p60 (VPU / VPU_VOUT-DVE /
 * SVPU scaler + MPEG GCTL clock & reset).
 *
 * This is a readable re-expression of the Redline-derived hdmi_1080p60_init().
 * The emitted MMIO write sequence — every address, value and ordering, and the
 * exact count of volatile reads/writes per register — is IDENTICAL to the
 * working transliteration; only the spelling changed.  Register names follow
 * xboot's mach-gx6605s headers (github.com/xboot/xboot, SPDX MIT) wherever our
 * offset matches theirs.  Where Redline's silicon programs an offset or value
 * that differs from xboot's own init, OURS is kept and the divergence is noted
 * in a comment (grep "DIVERGES").
 *
 * Entry: gx_vpu_1080p60_init().  It calls hdmi_tx_1080p60_init() at the same
 * mid-sequence point Redline calls sub_9383597C(0x21).
 */

typedef unsigned int u32;

extern void gx_timer_delay_us(unsigned int us);
extern void hdmi_tx_1080p60_init(void);

/* ---- device bases (absolute MMIO, same style as gx_hdmi_tx.c) ---- */
#define GX6605S_GCTL_BASE   0xa030a000u   /* MPEG GCTL: clocks, resets, source-select */
#define GX6605S_VPU_BASE    0xa4800000u   /* VPU core + internal video DAC */
#define GX6605S_VOUT_BASE   0xa4804000u   /* VPU_VOUT / DVE timing generator */
#define GX6605S_SVPU_BASE   0xa4900000u   /* scaler + display-fetch (SVPU) */

/* ---- MPEG GCTL (base + offset) ---- */
#define MPEG_CLD_RST0       (GX6605S_GCTL_BASE + 0x000) /* cold-reset data   */
#define MPEG_HOT_RST0       (GX6605S_GCTL_BASE + 0x00c) /* hot-reset  data   */
#define CLOCK_DIV_CONFIG0   (GX6605S_GCTL_BASE + 0x024) /* vout clock divider + DVE path enables */
#define SOURCE_SEL0         (GX6605S_GCTL_BASE + 0x170) /* video source select 0 */
#define SOURCE_SEL1         (GX6605S_GCTL_BASE + 0x174) /* video source select 1 */

/* ---- VPU core ---- */
#define VPU_EMPTY_GATE_1    (GX6605S_VPU_BASE  + 0x0f4) /* gx6605s_vpu EMPTY_GATE_1 */
#define VPU_DAC_MODE        (GX6605S_VPU_BASE  + 0x134) /* video DAC mode  */
#define VPU_DAC_ENABLE      (GX6605S_VPU_BASE  + 0x138) /* video DAC enable */
#define VPU_SCAN_LINE       (GX6605S_VPU_BASE  + 0x0e4) /* scan counter (read-only, debug) */

/* ---- VPU_VOUT / DVE ---- */
#define VOUT_CTRL           (GX6605S_VOUT_BASE + 0x000) /* TV_FORMAT/FRAME_FRE/DAC_OUT_MODE + enable */
#define VOUT_KICK           (GX6605S_VOUT_BASE + 0x004) /* 0x5A start kick */
#define VOUT_CLK_CTRL       (GX6605S_VOUT_BASE + 0x070)

/* ---- SVPU scaler / display fetch ---- */
#define SVPU_BUF(n)         (GX6605S_SVPU_BASE + (n) * 0x18) /* BUF0..2, stride 0x18 */
#define  BUFF_Y_TOP         0x00
#define  BUFF_Y_BOT         0x04
#define  BUFF_U_TOP         0x08
#define  BUFF_U_BOT         0x0c
#define SVPU_CAP_CTRL       (GX6605S_SVPU_BASE + 0x050)
#define SVPU_REG_68         (GX6605S_SVPU_BASE + 0x068) /* xboot leaves 0x68 unnamed */
#define SVPU_ZOOM_PHASE     (GX6605S_SVPU_BASE + 0x074)
#define SVPU_LATCH          (GX6605S_SVPU_BASE + 0x078) /* param-latch toggle (see note below) */
#define SVPU_DISP_REQ_BLOCK (GX6605S_SVPU_BASE + 0x080)
#define SVPU_DISP_CTRL      (GX6605S_SVPU_BASE + 0x084)
#define SVPU_FRAME_MODE     (GX6605S_SVPU_BASE + 0x090)

/* DIVERGES (offset): xboot names 0x78 "SYS_PARA" and latches updates at 0x7c
 * "PARA_UPDATE".  The working Redline sequence latches at 0x78, so that is what
 * SVPU_LATCH points at — kept as-is for byte-identical behavior. */

/* SVPU frame-buffer base used by the working image.
 * DIVERGES (value): Redline uses 0x93ED0000; xboot computes the fetch address
 * from the allocated framebuffer instead. */
#define SVPU_FB_BASE        0x93ED0000u

/* ---- MMIO primitives: one volatile read and/or one volatile write each,
 *      matching the original "VR(x) |= m" / "r = VR(x); ...; VR(x) = r" forms ---- */
static inline u32  vrd(u32 a)                 { return *(volatile u32 *)a; }
static inline void vwr(u32 a, u32 v)          { *(volatile u32 *)a = v; }
static inline void vset(u32 a, u32 set)       { vwr(a, vrd(a) | set); }
static inline void vclr(u32 a, u32 clr)       { vwr(a, vrd(a) & ~clr); }
static inline void vrmw(u32 a, u32 clr, u32 set) { vwr(a, (vrd(a) & ~clr) | set); }

/* single param-latch pulse: write 1 then 0 (original VR(0x78)=1; VR(0x78)=0) */
static inline void svpu_latch_pulse(void) { vwr(SVPU_LATCH, 1); vwr(SVPU_LATCH, 0); }

void gx_vpu_1080p60_init(void)
{
    u32 keep, fb;
    int k;

    /* ---- VPU_VOUT[0] reconfigure (Redline sub_93835850 code 9) ---------- */
    keep = vrd(VOUT_CTRL) & 0x3E000000;            /* preserve bits 29..25 */
    vwr(VOUT_CTRL, 0xE);
    vrmw(VOUT_CTRL, 0x000E0000, (1u << 17) | (1u << 18)); /* DAC_OUT_MODE/mux */
    vrmw(VOUT_CTRL, 0x3E000000, keep);             /* restore preserved bits */
    vset(VOUT_CTRL, 1u << 31);                      /* enable */
    vset(VOUT_CLK_CTRL, (1u << 3) | (1u << 4));

    /* ---- select the DVE path for 1080p60 -------------------------------- */
    vrmw(VPU_EMPTY_GATE_1, 0x00FF0000, (0x18u << 16) & 0xFF0000);

    vclr(SOURCE_SEL0,       1u << 5);
    vclr(CLOCK_DIV_CONFIG0, 1u << 7);
    vset(CLOCK_DIV_CONFIG0, 1u << 6);

    vclr(CLOCK_DIV_CONFIG0, 0x3Fu);                 /* clock divider field... */
    vset(CLOCK_DIV_CONFIG0, 7u);                     /* ...= 7  (DIVERGES: xboot uses 43) */

    vset(CLOCK_DIV_CONFIG0, 1u << 7);
    vclr(CLOCK_DIV_CONFIG0, 1u << 7);
    vset(SOURCE_SEL0,       1u << 5);

    vclr(CLOCK_DIV_CONFIG0, 1u << 8);
    vclr(CLOCK_DIV_CONFIG0, 1u << 9);
    vclr(CLOCK_DIV_CONFIG0, 1u << 10);
    vclr(CLOCK_DIV_CONFIG0, 1u << 11);
    vset(CLOCK_DIV_CONFIG0, 1u << 11);

    vset(SOURCE_SEL1, (1u << 25) | (1u << 26));

    /* ---- reset the video pipeline --------------------------------------- */
    vset(MPEG_HOT_RST0, 1u << 28);                  /* VPU hot-reset pulse */
    vclr(MPEG_HOT_RST0, 1u << 28);
    gx_timer_delay_us(20000);
    vset(MPEG_CLD_RST0, 1u << 7);                    /* cold-reset bit7 pulse */
    gx_timer_delay_us(2000);
    vclr(MPEG_CLD_RST0, 1u << 7);
    gx_timer_delay_us(2000);

    vwr(VOUT_KICK, 0x5A);

    /* ---- program the internal HDMI-TX encoder (Redline sub_9383597C 0x21) */
    hdmi_tx_1080p60_init();

    /* ---- video DAC + SVPU display-fetch setup --------------------------- */
    vwr(VPU_DAC_MODE, 0x1F);
    vwr(SVPU_DISP_REQ_BLOCK, 0xFFFF0000);
    vwr(VPU_DAC_ENABLE, 1);
    vset(SVPU_CAP_CTRL, (1u << 8) | (1u << 9));
    vwr(SVPU_ZOOM_PHASE, 0x23);

    /* init latch sequence: 0,1,0,1,0 */
    vwr(SVPU_LATCH, 0);
    vwr(SVPU_LATCH, 1);
    vwr(SVPU_LATCH, 0);
    vwr(SVPU_LATCH, 1);
    vwr(SVPU_LATCH, 0);

    /* three display buffers point at the fixed framebuffer base.
     * NB: 0x80000000u + fb wraps in 32 bits by design — reproduced exactly as
     * the working image computes it. */
    fb = SVPU_FB_BASE;
    for (k = 0; k < 3; k++) {
        vwr(SVPU_BUF(k) + BUFF_Y_TOP, 0x80000000u + fb);
        vwr(SVPU_BUF(k) + BUFF_Y_BOT, 0x800002D0u + fb);
        vwr(SVPU_BUF(k) + BUFF_U_TOP, 0x80065400u + fb);
        vwr(SVPU_BUF(k) + BUFF_U_BOT, 0x800656D0u + fb);
    }

    vclr(SVPU_CAP_CTRL, 1u);
    vclr(SVPU_DISP_CTRL, 1u << 31);
    svpu_latch_pulse();

    /* output format = 1 (Redline svpucfg code 9): bits 28..24 = 1 */
    vrmw(SVPU_CAP_CTRL, 0x1F000000, 1u << 24);
    svpu_latch_pulse();

    vset(SVPU_CAP_CTRL, 1u << 31);
    svpu_latch_pulse();

    vclr(SVPU_CAP_CTRL, 1u << 1);

    vrmw(SVPU_DISP_REQ_BLOCK, 0x07FF0000, 1u << 25);
    vrmw(SVPU_REG_68,         0x07FF0000, 1u << 25);

    vset(SVPU_FRAME_MODE, 1u);
    svpu_latch_pulse();
}
