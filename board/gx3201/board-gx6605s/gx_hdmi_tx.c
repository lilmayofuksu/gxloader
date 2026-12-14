/* gx6605s internal HDMI transmitter (MMIO 0xA4F00000) driver, 1080p60.
 * Ported from Redline gxloader_redline.elf sub_9383597C(0x21)->sub_93836EC8(cfg,0x10).
 * VERIFY each function's objdump against Redline before trusting on HW. */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

extern void gx_timer_delay_us(unsigned int us);

#define ENC 0xA4F00000u
/* sub_93836494 */
static void e_wb(u16 reg, u8 val){ *(volatile u8 *)(ENC + (((u32)reg & 0xffff) << 2)) = val; }
/* sub_93836460: RMW bitfield with exact guards */
static void e_wf(u8 val, u16 reg, u8 off, u8 width)
{
	u8 mask; volatile u8 *p;
	if (width == 0) return;
	mask = (u8)(((u32)1 << width) - 1);
	if (mask < val) return;
	p = (volatile u8 *)(ENC + (((u32)reg & 0xffff) << 2));
	*p = (u8)((*p & (u8)~(mask << off)) | ((val & mask) << off));
}

static u8 HC[0x80];
#define B(o)  (HC[(o)])
#define H(o)  (*(volatile u16 *)&HC[(o)])
#define W(o)  (*(volatile u32 *)&HC[(o)])

/* ---- leaf field-writers (base b), verified trivial ---- */
static void f_DB8(u16 b,u8 v){ e_wf(v,(u16)(0xB4+b),0,4); }
static void f_DE4(u16 b,u8 v){ e_wf(v,(u16)(0xB5+b),4,4); }
static void f_E10(u16 b,u8 v){ e_wf(v,(u16)(0xB5+b),0,4); }
static void f_D28(u16 b,u8 v){ e_wf((u8)(v!=0),(u16)(b+0x18),2,1); }
static void f_D4C(u16 b,u8 v){ e_wf(v,(u16)(b+4),4,3); }
static void f_D70(u16 b,u8 v){ e_wf(v,(u16)(b+3),4,4); }
static void f_D94(u16 b,u8 v){ e_wf(v,(u16)(b+3),0,4); }
static void a_898(u16 b,u8 v){ e_wf(v,(u16)(b+0x19),0,2); }
static void a_8BC(u16 b,u8 v){ e_wf(v,(u16)(b+0x19),4,2); }
static void a_8E0(u16 b,u8 v){ e_wf(v,(u16)(b+0x1A),6,2); }
static void a_904(u16 b,u8 v){ e_wf(v,(u16)(b+0x1A),4,2); }
static void a_928(u16 b,u8 v){ e_wf(v,(u16)(b+0x19),6,1); }
static void a_94C(u16 b,u8 v){ e_wf(v,(u16)(b+0x1A),0,4); }
static void a_970(u16 b,u8 v){ e_wf((u8)(v!=0),(u16)(b+0x1B),7,1); }
static void a_994(u16 b,u8 v){ e_wf(v,(u16)(b+0x1B),4,3); e_wf(3,(u16)(b+0x1A),6,2); }
static void a_9D0(u16 b,u8 v){ e_wf(v,(u16)(b+0x1B),2,2); }
static void a_9F4(u16 b,u8 v){ e_wf(v,(u16)(b+0x1B),0,2); }
static void a_A18(u16 b,u8 v){ e_wb((u16)(b+0x1C),v); }
static void a_A38(u16 b,u8 v){ e_wf((u8)(v!=0),(u16)(b+0x19),3,1); }
static void a_AB8(u16 b,u8 v){ e_wf((u8)(v!=0),(u16)(b+0x19),2,1); }
static void a_A5C(u16 b,u16 lo,u16 hi){ e_wb((u16)(b+0x1D),(u8)lo); e_wb((u16)(b+0x1E),(u8)(lo>>8)); e_wb((u16)(b+0x1F),(u8)hi); e_wb((u16)(b+0x20),(u8)(hi>>8)); }
static void a_ADC(u16 b,u16 lo,u16 hi){ e_wb((u16)(b+0x21),(u8)lo); e_wb((u16)(b+0x22),(u8)(lo>>8)); e_wb((u16)(b+0x23),(u8)hi); e_wb((u16)(b+0x24),(u8)(hi>>8)); }
static void a_B38(u16 b,u8 v){ e_wf(v,(u16)(0xE0+b),0,4); }
static void h_544(u16 reg,u8 flag){ e_wf((u8)(flag==0),(u16)(reg+5),0,1); }
static u8  h_568(u16 reg){ return (u8)(*(volatile u8 *)(ENC+((((u32)(reg+4))&0xffff)<<2)) & 1); }
static void h_580(u16 a,u16 bb,u8 c){ u16 r=(u16)(a+0x3020); gx_timer_delay_us(100); e_wb((u16)(r+1),c); e_wb((u16)(r+2),(u8)(bb>>8)); e_wb((u16)(r+3),(u8)bb); e_wf(1,(u16)(r+6),4,1); }
static u8  h_634(void){ if (B(0xD)!=0) return 1; return (u8)(H(0x10)!=0); }

/* sub_938364A8(base,flag) -> 0x1200 block */
static void h_4A8(u16 base,u8 flag)
{
	u16 r=(u16)(base+0x1200);
	e_wf(0,r,4,1);
	if (flag){ e_wf(flag,r,0,1); e_wb((u16)(r+0x1B),flag); e_wb((u16)(r+0x1A),flag); e_wb((u16)(r+0x19),flag); }
	else { e_wb((u16)(r+0x1B),0); e_wb((u16)(r+0x1A),0); e_wb((u16)(r+0x19),0xff); e_wf(flag,r,0,1); }
}

/* sub_93836648 CSC. For 1080p60 we reach [8]!=[4], [4]==0, [0x34]==1 branch. */
static void h_648(void)
{
	if (W(8) == W(4)) {                 /* identity */
		int i; u16 r;
		for (i=0;i<4;i++){ r=(u16)(0x44+i*2); H(r)=0; H((u16)(r+0x10))=0; H((u16)(r+8))=0; }
		H(0x44)=0x2400; H(0x56)=0x2000; H(0x50)=0x2000; H(0x4A)=0x7FDA; B(0x5C)=1; return;
	}
	if (W(4)==0) {
		if (B(0x34)==1){
			H(0x44)=0x2400; H(0x46)=0x6926; H(0x48)=0x74FD; H(0x4A)=0x00E8;
			H(0x54)=0x2400; H(0x56)=0x2CDD; H(0x58)=0;      H(0x5A)=0x7E74;
			H(0x4C)=0x2400; H(0x4E)=0;      H(0x50)=0x38B4; H(0x52)=0x7E15; B(0x5C)=1; return;
		}
		/* [0x34]==2 (0x938366f4): BT.601-ish set */
		H(0x44)=0x2400; H(0x46)=0x7106; H(0x48)=0x7A02; H(0x4A)=0x0081;
		H(0x54)=0x2400; H(0x56)=0x3264; H(0x58)=0;      H(0x5A)=0x7E47;
		H(0x4C)=0x2400; H(0x4E)=0;      H(0x50)=0x3B61; H(0x52)=0x7DFF; B(0x5C)=1; return;
	}
	/* [4]!=0 path (0x93836758): [0x34]==1 / ==2 */
	if (B(0x34)==1){
		H(0x44)=0x2591; H(0x46)=0x1322; H(0x48)=0x074B; H(0x4A)=0x2000;
		H(0x54)=0x6535; H(0x56)=0x2000; H(0x58)=0x7ACC; H(0x5A)=0x0200;
		H(0x4C)=0x6ACD; H(0x4E)=0x7534; B(0x5C)=1; return;
	}
	H(0x44)=0x2DC5; H(0x46)=0x0D9B; H(0x48)=0x049E; H(0x4A)=0x2000;
	H(0x54)=0x62F0; H(0x56)=0x2000; H(0x58)=0x7D11; H(0x5A)=0x0200;
	H(0x4C)=0x6756; H(0x4E)=0x78AB; H(0x50)=0; H(0x52)=0; B(0x5C)=1;
}

/* sub_93836B64(base=0, struct). Audio/CSC-enable/packet. b = reg base per group. */
static void h_B64(void)
{
	u16 b;
	/* sub_93836898 color input/output: Redline sub_93836B64 head computes r3 from [4] */
	/* color group @0xC00 */
	b = (u16)(0xC00 + 0);
	a_8BC(b, (u8)B(0x35));
	/* audio N/CTS/layout @0x1100 (base 0x1100) */
	b = (u16)(0x1100 + 0);
	a_904(b, (u8)B(0x39));
	a_94C(b, (u8)B(0x3A));
	a_970(b, (u8)(B(0x33)!=1));   /* approx; see caveats */
	a_9D0(b, (u8)B(0x32));
	a_9F4(b, (u8)B(0x37));
	/* AVmute/packets */
	a_A18(b, (u8)(((B(0x3D)+1)*(H(0x10)+1))-1));
}

/* sub_93836E3C(base=0, struct) -> TMDS block */
static void h_E3C(void)
{
	u16 b = 0x1000;
	f_DB8(b,1); f_DE4(b,1); f_E10(b,1);
	f_D28(b,(u8)(B(0x33)==1?0:1));
	b = 0x1100;
	f_D4C(b,0); f_D70(b,1); f_D94(b,1);
	h_B64();
}

void hdmi_tx_1080p60_init(void)
{
	int i; u8 r13, r12, t;
	for (i=0;i<0x80;i++) HC[i]=0;
	/* phase 1 defaults */
	W(4)=0; W(8)=1;
	B(0x36)=8; B(0x38)=0xff; H(0x3A)=0xffff; H(0x3C)=0xffff; H(0x3E)=0xffff; H(0x40)=0xffff;
	/* phase 1 timing (param 0x10 / case 0x93836FBA) */
	B(0xE)=0x10; H(0x10)=0; H(0x12)=0x3A02; B(0x14)=0; H(0x16)=0x780; H(0x18)=0x118;
	H(0x1A)=0; H(0x1C)=0x10; H(0x1E)=0x58; H(0x20)=0x2C; B(0x22)=0; H(0x24)=0x438;
	H(0x26)=0x2D; H(0x28)=0; H(0x2A)=9; H(0x2C)=4; H(0x2E)=5; B(0x30)=0; B(0)=0; B(0xC)=8;
	B(0x34)=1;

	e_wf(0xF,0x1063,4,4);
	if (B(0)==0 && h_634()) return;

	h_4A8(0,1);
	r13 = 1;                                  /* sub_938364A8 returns 1 */
	e_wf(0,     0x1000, 7, r13);
	e_wf(B(0x30),0x1000,6, r13);
	e_wf(B(0x22),0x1000,5, r13);
	e_wf(1,     0x1000, 4, r13);
	e_wf(B(0),  0x1000, 3, r13);
	e_wf(B(0x14),0x1000,1, r13);
	e_wf(B(0x14),0x1000,0, r13);
	e_wb(0x1005,(u8)H(0x24)); e_wf((u8)(H(0x24)>>8),0x1006,0,4);
	e_wb(0x1001,(u8)H(0x16)); e_wf((u8)(H(0x16)>>8),0x1002,0,5);
	e_wb(0x1003,(u8)H(0x18)); e_wf((u8)(H(0x18)>>8),0x1004,0,5);
	e_wb(0x1007,B(0x26));
	e_wb(0x1008,(u8)H(0x1E)); e_wf((u8)(H(0x1E)>>8),0x1009,0,4);
	e_wb(0x100A,(u8)H(0x20)); e_wf((u8)(H(0x20)>>8),0x100B,0,r13);
	e_wb(0x100C,B(0x2C));
	e_wf(B(0x2E),0x100D,0,6);
	e_wb(0x1011,0xC); e_wb(0x1012,0x20); e_wb(0x1013,1);
	e_wb(0x1014,0xB); e_wf(0x16,0x1016,0,6); e_wf(0x21,0x1015,0,6);
	e_wf((u8)(H(0x10)+1),0x10E0,4,4);

	/* [4]==0 so continue */
	/* [0xC]==8 -> r12=3, r11=4 */
	r12 = 3; { u8 r11 = 4;
	e_wf(B(0xD),0x801,0,4);
	e_wf(1,0x802,0,1);
	e_wf((u8)(B(0xD)>1),0x804,4,1);
	e_wf((u8)(B(0xD)<=1),0x804,2,1);
	e_wf(r11,0x801,4,4);
	}
	e_wf(B(0x33),0x802,5,1);
	e_wf(0,0x803,0,2);
	/* r12==3 -> else-path */
	e_wf(1,0x804,6,1); e_wf(0,0x804,5,1); e_wf(0,0x804,3,1);
	e_wf(1,0x802,2,1); e_wf(1,0x802,1,1); e_wf(r12,0x804,0,2);

	/* pixel-rep select (sub_93836620/660C). [8]=1,[4]=0 -> h_620: [8]!=2, [4]<=1 ->1 */
	t = 0; r13 = 4;                 /* [0xC]==8 -> r13=4 */
	e_wf(t,0x4100,4,2);
	e_wf(0,0x4100,0,2);             /* r12 pixelrep = 0 here (approx; see caveats) */
	h_648();
	e_wb(0x4103,(u8)H(0x44)); e_wf((u8)(H(0x44)>>8),0x4102,0,7);
	e_wb(0x4105,(u8)H(0x46)); e_wf((u8)(H(0x46)>>8),0x4104,0,7);
	e_wb(0x4107,(u8)H(0x48)); e_wf((u8)(H(0x48)>>8),0x4106,0,7);
	e_wb(0x4109,(u8)H(0x4A)); e_wf((u8)(H(0x4A)>>8),0x4108,0,7);
	e_wb(0x410B,(u8)H(0x54)); e_wf((u8)(H(0x54)>>8),0x410A,0,7);
	e_wb(0x410D,(u8)H(0x56)); e_wf((u8)(H(0x56)>>8),0x410C,0,7);
	e_wb(0x410F,(u8)H(0x58)); e_wf((u8)(H(0x58)>>8),0x410E,0,7);
	e_wb(0x4111,(u8)H(0x5A)); e_wf((u8)(H(0x5A)>>8),0x4110,0,7);
	e_wb(0x4113,(u8)H(0x4C)); e_wf((u8)(H(0x4C)>>8),0x4112,0,7);
	e_wb(0x4115,(u8)H(0x4E)); e_wf((u8)(H(0x4E)>>8),0x4114,0,7);
	e_wb(0x4117,(u8)H(0x50)); e_wf((u8)(H(0x50)>>8),0x4116,0,7);
	e_wb(0x4119,(u8)H(0x52)); e_wf((u8)(H(0x52)>>8),0x4118,0,7);
	e_wf(B(0x5C),0x4101,0,2);
	e_wf(r13,0x4101,4,4);

	/* [8]==1 continue; [0xC]==8 -> r13b=1 */
	{ u8 r13b=1, r12b;
	r12b = 8;                        /* [8]==1 select */
	e_wf(0,0x200,7,1);
	e_wf((u8)(r12b+r13b),0x200,0,5);
	e_wb(0x202,0); e_wb(0x203,0); e_wf(1,0x201,0,1);
	e_wb(0x204,0); e_wb(0x205,0); e_wf(1,0x201,1,1);
	e_wb(0x206,0); e_wb(0x207,0); e_wf(1,0x201,2,1);
	}
	e_wf((u8)(W(8)!=W(4)),0x4004,0,1);
	e_wf(0,0x4001,0,1); e_wf(0,0x4001,1,1);
	e_wf((u8)(B(0xD)==0),0x4001,2,1);
	e_wf((u8)((W(8)!=W(4))^1),0x4001,4,1);
	e_wf(1,0x4001,3,1); e_wf(1,0x4001,5,1); e_wf(1,0x4001,6,1);

	h_E3C();
	if (B(0xD)!=0) return;
	/* --- sub_93836EC8 tail: final enable + packet/infoframe (r13=1) --- */
	e_wf(0, 0x3000, 3, 1);
	e_wf(1, 0x3000, 4, 1);
	h_544(0x4000, 0);
	h_544(0x4000, 1);
	e_wf(1, 0x4007, 0, 1);
	e_wf(1, 0x3001, 5, 1);
	e_wf(0x69, 0x3020, 0, 7);
	e_wf(0, 0x3001, 5, 1);
	h_580(0, 0x70, 0x1E);
	h_580(0, 0x800, 0x13);
	h_580(0, 6, 0x19);
	h_580(0, 4, 0x17);
	h_580(0, 0x8000, 5);
	/* 1080p60: sub_938365EC()==0x3A02 branch (loc_9383781A) */
	h_580(0, 0xA0, 6);
	h_580(0, 0xA, 0x15);
	h_580(0, 0x8009, 9);
	h_580(0, 0x6DC, 0x10);
	h_580(0, 0x210, 0xE);
	e_wf(1, 0x3000, 2, 1);
	e_wf(1, 0x3000, 3, 1);
	e_wf(0, 0x3000, 4, 1);
	/* wait for HDMI output ready: poll sub_93836568(0x3000) bit0, bounded */
	{ int w; for (w = 0; w < 0x3A98; w++) if ((w % 0x64) == 0) { gx_timer_delay_us(1000); if (h_568(0x3000)) break; } }
}
