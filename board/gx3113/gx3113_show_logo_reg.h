/*****************************************************************************
 * 						   CONFIDENTIAL								
 *        Hangzhou GuoXin Science and Technology Co., Ltd.             
 *                      (C)2006, All right reserved
 ******************************************************************************

 ******************************************************************************
 * File Name :	gx3110_video_dec_reg.h
 * Author    : 	0077
 * Project   :	GX-RDC-MPEG2
 * Type      :	Driver
 ******************************************************************************
 * Purpose   :	
 ******************************************************************************
 * Release History:
 VERSION	Date			  AUTHOR         Description
 0.0  	2006.12.22	      0077	         creation
 *****************************************************************************/
/* Define to prevent recursive inclusion */
#ifndef __GX3110_SHOW_LOGO_REG_H__
#define __GX3110_SHOW_LOGO_REG_H__

/* Includes --------------------------------------------------------------- */

/* Exported Macros -------------------------------------------------------- */
#define CONFIG_BASE_ADDR						(0x0050A000)

#define VIDEO_DEC_0_BASE_ADDR			    (0x0101C000)
#define VIDEO_DISP_0_BASE_ADDR			    (0x01030000)
#define VIDEO_DISP_CTRL_BASE_ADDR		    (0x01030800)

#define VPU_REG_BASE_ADDR         			(0x01100000)

#define DEMUX_BASE_SYS                		(0x01502000)

//#define SDRAMBaseAddress                  	(0x01000000)

#define TV_BASE_ADDR            				(0x01104000)

/* Exported Types --------------------------------------------------------- */
struct config_regs {
	unsigned int   cfg_mpeg_cold_reset;        
	unsigned int   cfg_mpeg_cold_reset_set;    
	unsigned int   cfg_mpeg_cold_reset_clr;
	unsigned int   cfg_mpeg_hot_reset;        
	unsigned int   cfg_mpeg_hot_reset_set;    
	unsigned int   cfg_mpeg_hot_reset_clr;
	unsigned int   cfg_mepg_clk_inhibit;
	unsigned int   cfg_mepg_clk_inhibit_set;
	unsigned int   cfg_mepg_clk_inhibit_clr;
	unsigned int   cfg_clk;
	unsigned int   cfg_dto1;          
	unsigned int   cfg_dto2;
	unsigned int   cfg_dto3;          
	unsigned int   cfg_dto4;
	unsigned int   cfg_dto5;          
	unsigned int   cfg_dto6;
	unsigned int   cfg_dto7;          
	unsigned int   cfg_dto8;
	unsigned int   cfg_dto9;          
	unsigned int   cfg_dto10; /* 0x4c */
	unsigned int   cfg_resv0[28];
	unsigned int   cfg_pll1;       /* 0xc0 */
	unsigned int   cfg_pll2;
	unsigned int   cfg_pll3;
	unsigned int   cfg_pll4;
	unsigned int   cfg_pll5;
	unsigned int   cfg_pll6;
	unsigned int   cfg_pll7;
	unsigned int   cfg_pll8;
	unsigned int   cfg_resv1[8];
	unsigned int   cfg_usb_config; /* 0x100 */
	unsigned int   cfg_usb1_config;
	unsigned int   cfg_resv2[6];
	unsigned int   cfg_emi_config;  /* 0x120 */
	unsigned int   cfg_resv3[3]; 
	unsigned int   cfg_resv4; //pin_interconnect  /* 0x130 */
	unsigned int   cfg_resv5; //pin_interconnect
	unsigned int   cfg_resv6; //pin_interconnect
	unsigned int   cfg_resv7[5];
	unsigned int   cfg_dll_config; /* 0x150 */
	unsigned int   cfg_resv8[3];
	unsigned int   cfg_pdm_sel_1; /* 0x160 */
	unsigned int   cfg_pdm_sel_2;
	unsigned int   cfg_pdm_sel_3;
	unsigned int   cfg_resv9;
	unsigned int   cfg_source_sel; /* 0x170 */
	unsigned int   cfg_resv10[3];
	unsigned int   cfg_chip_info; /* 0x180 */
	unsigned int   cfg_resv11[3];
	unsigned int   cfg_efuse_data; /* 0x190 */
	unsigned int   cfg_efuse_ctrl;
	unsigned int   cfg_resv12[2];
	unsigned int   cfg_audio_codec_data; /* 0x1a0 */
	unsigned int   cfg_audio_codec_ctrl; 
	unsigned int   cfg_resv13[2];
	unsigned int   cfg_eth_config; /* 0x1b0 */
};

#define BLK1                                (6)

#define DISPREGBLK0                     (2)
#define DISPREGBLK3                     (2)
#define DISPREGBLK4                     (16)
#define DISPREGBLK5                     (4)
#define DISPREGBLK6                     (46)
#define DISPREGBLK7                     (1)
struct videodec_regs{
	unsigned int    video_ctrl         ;
	unsigned int    decode_size        ;
	unsigned int    decode_format      ;
	unsigned int    display_size       ;
	unsigned int    display_format     ;
	unsigned int    video_pic_head0    ;
	unsigned int    video_pic_head1    ;
	unsigned int    video_pts          ;
	unsigned int    video_int_en       ;
	unsigned int    video_int          ;
	unsigned int    video_rev0         ;
	unsigned int    dct_coef_h         ;
	unsigned int    dct_coef_l         ;
	unsigned int    max_pic_size       ;
	unsigned int    video_status       ;
	unsigned int    video_rev1[BLK1]   ;
	unsigned int    video_error        ;
	unsigned int    video_head_pos     ;
};

struct videodisp_regs {	
	unsigned int  esv_start_addr                   ;
	unsigned int  esv_end_addr                     ;
	unsigned int  esa_start_addr                   ;
	unsigned int  esa_end_addr                     ;
	unsigned int  frame0_top_start_addr            ;
	unsigned int  frame0_bottom_start_addr         ;
	unsigned int  frame1_top_start_addr            ;
	unsigned int  frame1_bottom_start_addr         ;
	unsigned int  frame2_top_start_addr            ;
	unsigned int  frame2_bottom_start_addr         ;
	unsigned int  win_start_addr                   ;
	unsigned int  win_end_addr                     ;
	unsigned int  disp_rev0[DISPREGBLK0]           ;
	unsigned int  ts_start_addr                    ;
	unsigned int  ts_end_addr                      ;    
	unsigned int  pes_start_addr                   ;
	unsigned int  pes_end_addr                     ;
	unsigned int  esv_gate_config1                 ;
	unsigned int  esv_gate_config2                 ;
	unsigned int  esa_gate_config1                 ;
	unsigned int  esa_gate_config2                 ;
	unsigned int  es_control                       ;
	unsigned int  pts_config                       ;
	unsigned int  video_protect                    ;
	unsigned int  es_counter                       ;
	unsigned int  esa_req_gate                     ;
	unsigned int  disp_status                      ;
	unsigned int  disp_rev1                        ;
	unsigned int  disp_int_en                      ;
	unsigned int  disp_int                         ;
	unsigned int  frame3_top_start_addr            ;
	unsigned int  frame3_bottom_start_addr         ;
	unsigned int  fifo_empty                       ;
	unsigned int  frame_rate_adj                   ;
	unsigned int  little_pic_mode                  ;
	unsigned int  disp_rev2                        ;
	unsigned int  es_clr                           ;
	unsigned int  pts_error_gate                   ;
	unsigned int  disp_rev3[DISPREGBLK3]           ;
	unsigned int  pes_gate_config1                 ;
	unsigned int  pes_gate_config2                 ;
	unsigned int  disp_rev4[DISPREGBLK4]           ;
	unsigned int  disp_mode                        ;
	unsigned int  demux_esv_over_gate              ;
	unsigned int  demux_esa_over_gate              ;
	unsigned int  bt656_frame0_top_start_addr      ;
	unsigned int  bt656_frame0_bottom_start_addr   ;
	unsigned int  bt656_frame1_top_start_addr      ;
	unsigned int  bt656_frame1_bottom_start_addr   ;
	unsigned int  i2s_out_start_addr               ;
	unsigned int  i2s_out_end_addr                 ;
	unsigned int  audio_play_under_gate_config     ;
	unsigned int  audio_play_add                   ;
	unsigned int  disp_rev5[DISPREGBLK5]           ;
	unsigned int  frame0_p1_top_start_addr         ;
	unsigned int  frame0_p1_bottom_start_addr      ;
	unsigned int  frame1_p1_top_start_addr         ;
	unsigned int  frame1_p1_bottom_start_addr      ;
	unsigned int  frame2_p1_top_start_addr         ;
	unsigned int  frame2_p1_bottom_start_addr      ;
	unsigned int  frame3_p1_top_start_addr         ;
	unsigned int  frame3_p1_bottom_start_addr      ;
	unsigned int  disp_rev6[DISPREGBLK6]           ;
	unsigned int  disp_fifo                        ;
	unsigned int  disp_control                     ;
	unsigned int  pp_enable                        ;
	unsigned int  start_mask                       ;
	unsigned int  frame_wb_flag0                   ;
	unsigned int  frame_wb_flag1                   ;
	unsigned int  esv_cnt                          ;
	unsigned int  esa_cnt                          ;
	unsigned int  frame_wb_flag2                   ;
	unsigned int  frame_wb_flag3                   ;
	unsigned int  esv_read_addr                    ; // 0x1030000 + 0x228 
	unsigned int  disp_rev7[DISPREGBLK7]           ;
	unsigned int  avs_frame0_start_addr            ;
	unsigned int  avs_frame1_start_addr            ;
	unsigned int  avs_frame2_start_addr            ;
	unsigned int  avs_frame3_start_addr            ;
	unsigned int  col_mv_start_addr                ;
	unsigned int  intra_ref_start_addr             ; 
	unsigned int  pts_frame0_addr		       ;// 0x1030000 + 0x248
	unsigned int  pts_frame1_addr		       ;
	unsigned int  pts_frame2_addr		       ;
	unsigned int  pts_frame3_addr		       ;
};

struct videodisp_ctrl_regs {   
	unsigned int  video_enable                     ;
	unsigned int  es_buf_filter_num                ;
	unsigned int  es_buf_filter_num_r              ;
	unsigned int  video_decoding_program           ;
	unsigned int  video_decoding_priority          ;
};

struct vpu_reg {
	unsigned int    rPP_CTRL;               //0x00
	unsigned int    rPP_ZOOM;               
	unsigned int    rPP_SWITCH;             
	unsigned int    rPP_SIZE;               
	unsigned int    rPP_POSITION;           //0x10
	unsigned int    rPP_LEN_PHASE;
	unsigned int    rPP_BACK_COLOR;
	unsigned int    rMIX_CTRL;              
	unsigned int    rOSD_CTRL;              //0x20
	unsigned int    rOSD_FIRST_HEAD;
	unsigned int    rSPIC_CTRL;
	unsigned int    rSPIC_ADDR;             
	unsigned int    rSPIC_HEIGHT;           //0x30
	unsigned int    rSPIC_WIDTH;
	unsigned int    rSVPP_CTRL;
	unsigned int    rSVPP_ZOOM;
	unsigned int    rSVPP_SIZE;             //0x40
	unsigned int    rCAP_CTRL;
	unsigned int    rCAP_ADDR;
	unsigned int    rCAP_HEIGHT;
	unsigned int    rCAP_WIDTH;             //0x50
	unsigned int    rVBI_CTRL;
	unsigned int    rVBI_ADDR;              //0x58
	unsigned int    rBUFF_CTRL1;
	unsigned int    rBUFF_CTRL2;
	unsigned int    rUNUSED1;               
	unsigned int    rKEY_COLOR;             //0x68
	unsigned int    rDL_COUNT0_MASK;
	unsigned int    rDL_COUNT1_MASK;
	unsigned int    rDL_COUNT2_MASK;
	unsigned int    rDL_COUNT3_MASK;
	unsigned int    rUNUSED2[33];
	unsigned int    rPHASE[64];             
	unsigned int    rFLICKER[64];          
};

/* Exported Macros --------------------------------------------------------- */
#define SET_BIT(reg,bit)                                          \
do                                                                \
{                                                                 \
	unsigned int Reg = (reg);                                 \
	((Reg)   |=  (1UL << (bit)));                             \
	(reg) = Reg;                                              \
}while(0)

#define CLR_BIT(reg,bit)                                          \
do                                                                \
{                                                                 \
	unsigned int Reg = (reg);                                 \
	((Reg)   &=  ~(1UL << (bit)));                            \
	(reg) = Reg;                                              \
}while(0)

#define GET_BIT(reg,bit)  \
	(((reg)  >>  (bit)) & 0x01)

#define SET_BITS(reg,bits)                                        \
do                                                                \
{                                                                 \
	unsigned int Reg = (reg);                                 \
	((Reg)   |=  (bits));                                     \
	(reg)     = Reg;                                          \
}while(0)

#define CLR_BITS(reg,bits)                                        \
do                                                                \
{                                                                 \
	unsigned int Reg = (reg);                                 \
	((Reg)   &=  ~(bits));                                    \
	(reg)     = Reg;                                          \
}while(0)

#define GET_FEILD(reg,mask,offset)  \
	(((reg)  &   (mask)) >> (offset))

#define SET_VAL(reg,val)        \
	((reg)   =   (val))

#define REG_SET_FIELD(reg,mask,val,offset) do {                   \
	unsigned int Reg = *(volatile unsigned int *)(reg);       \
	Reg  &=  ~(mask);                                         \
	Reg  |=  ((val) << (offset)) & (mask);                    \
	*(volatile unsigned int *)(reg) = Reg;                    \
}while(0)

#define REG_SET_BIT(reg,bit) do {                                 \
	unsigned int Reg = *((volatile unsigned int *)(reg));     \
	Reg   |=  1UL << (bit);                                   \
	*((volatile unsigned int *)(reg)) = Reg;                  \
}while(0)

#define REG_CLR_BIT(reg,bit) do {                                 \
	unsigned int Reg = *((volatile unsigned int *)(reg));     \
	Reg   &=  ~(1UL << (bit));                                \
	*((volatile unsigned int *)(reg)) = Reg;                  \
}while(0)

#define REG_SET_VAL(reg,val)                                      \
	*((volatile unsigned int *)(reg)) = (val)

/* Exported Macros --------------------------------------------------------- */

/* video dec */
/*register rVIDEO_FORMAT bit defines¡¢mask defines¡¢value defines*/
#define bVIDEO_FORMAT_ASPECT_RATIO          (0)
#define mVIDEO_FORMAT_ASPECT_RATIO          (0x0F << bVIDEO_FORMAT_ASPECT_RATIO  )

#define bVIDEO_FORMAT_CHROMA_FORMAT         (4)
#define mVIDEO_FORMAT_CHROMA_FORMAT         (0x03 << bVIDEO_FORMAT_CHROMA_FORMAT )

#define bVIDEO_FORMAT_FRAME_RATE            (13)
#define mVIDEO_FORMAT_FRAME_RATE            (0x0F << bVIDEO_FORMAT_FRAME_RATE    )   

#define bVIDEO_PROGRESSIVE_SEQUENCE         (18)
#define mVIDEO_PROGRESSIVE_SEQUENCE         (0x01 << bVIDEO_PROGRESSIVE_SEQUENCE )

#define bVIDEO_FORMAT_MPEG_FORMAT           (27)
#define mVIDEO_FORMAT_MPEG_FORMAT           (0x01 << bVIDEO_FORMAT_MPEG_FORMAT   )

#define bVIDEO_CTRL_DECODE_EN               (13)

#define bVIDEO_INT_READY                    (13)
#define bVIDEO_INT_NEW_FRAME                (5)

#define mVIDEO_INT_READY                    (0x01   << bVIDEO_INT_READY          )
#define mVIDEO_INT_NEW_FRAME                (0x01   << bVIDEO_INT_NEW_FRAME      )

/* Macros for getting video interrupts status */
#define VIDEO_GET_READY_STATUS(rp)          \
	GET_BIT(    \
			rp->video_int,   \
			bVIDEO_INT_READY)

#define VIDEO_GET_NEW_FRAME_STATUS(rp)      \
	GET_BIT(    \
			rp->video_int,   \
			bVIDEO_INT_NEW_FRAME)

#define VIDEO_GET_DECODEV_SIZE(rp)           \
	(rp->decode_size & 0xFFFF)
#define VIDEO_GET_DECODEH_SIZE(rp)           \
	((rp->decode_size >> 16) & 0xFFFF)

#define VIDEO_GET_FRAME_RATE(rp)        \
	GET_FEILD(  \
			rp->decode_format,   \
			mVIDEO_FORMAT_FRAME_RATE,     \
			bVIDEO_FORMAT_FRAME_RATE)

#define VIDEO_GET_ASPECT_RAITO(rp)      \
	GET_FEILD(rp->decode_format,   \
			mVIDEO_FORMAT_ASPECT_RATIO,   \
			bVIDEO_FORMAT_ASPECT_RATIO)

#define VIDEO_GET_MPEG_FORMAT(rp)       \
	GET_BIT(    \
			rp->decode_format,   \
			bVIDEO_FORMAT_MPEG_FORMAT)

#define VIDEO_GET_PROGRESSIVE_SEQUENCE(rp)       \
	GET_BIT(    \
			rp->decode_format,   \
			bVIDEO_PROGRESSIVE_SEQUENCE)

#define VIDEO_START_DECODE(rp)          \
	SET_BIT(    \
			rp->video_ctrl,  \
			bVIDEO_CTRL_DECODE_EN)
#define VIDEO_STOP_DECODE(rp)            \
	CLR_BIT(    \
			rp->video_ctrl,  \
			bVIDEO_CTRL_DECODE_EN)

/* Exported Macros --------------------------------------------------------- */
// rPTS_CONFIG
#define bDISP_PTS_CONFIG_REPEAT_MODE    (25)
#define bDISP_PTS_CONFIG_REPEAT_NUM     (17)
#define bDISP_PTS_CONFIG_ADJ_EN         (0)

#define mDISP_PTS_CONFIG_REPEAT_NUM     (0xFF << bDISP_PTS_CONFIG_REPEAT_NUM)

// rVIDEO_ENABLE
#define bDISP_VIDEO_ENABLE_P0           (0)
#define bDISP_VIDEO_ENABLE_P1           (1)

#define vDISP_VIDEO_ENABLE_P0           (0x01 << bDISP_VIDEO_ENABLE_P0)
#define vDISP_VIDEO_ENABLE_P1           (0x01 << bDISP_VIDEO_ENABLE_P1)

#define DISP_SET_ESV_SADDR(rp,value)    SET_VAL(rp->esv_start_addr,value)
#define DISP_SET_ESV_EADDR(rp,value)    SET_VAL(rp->esv_end_addr,value)

#define DISP_SET_FRAME0_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame0_top_start_addr,value);                              \
}while(0);

#define DISP_SET_FRAME1_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame1_top_start_addr,value);                              \
}while(0);

#define DISP_SET_FRAME2_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame2_top_start_addr,value);                              \
}while(0);

#define DISP_SET_FRAME3_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame3_top_start_addr,value);                              \
}while(0);

#define DISP_SET_FRAME4_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame0_p1_top_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME5_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame1_p1_top_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME6_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame2_p1_top_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME7_TSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame3_p1_top_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME0_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame0_bottom_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME1_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame1_bottom_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME2_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame2_bottom_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME3_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame3_bottom_start_addr,value);                           \
}while(0);

#define DISP_SET_FRAME4_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame0_p1_bottom_start_addr,value);                        \
}while(0);

#define DISP_SET_FRAME5_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame1_p1_bottom_start_addr,value);                        \
}while(0);

#define DISP_SET_FRAME6_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame2_p1_bottom_start_addr,value);                        \
}while(0);

#define DISP_SET_FRAME7_BSADDR(rp,value)                                        \
	do                                                                              \
{                                                                               \
	SET_VAL(rp->frame3_p1_bottom_start_addr,value);                        \
}while(0);

#define DISP_PP_ENABLE(rp)              SET_VAL(rp->pp_enable,0x01)
#define DISP_PP_DISABLE(rp)             SET_VAL(rp->pp_enable,0)

#define DISP_CLR_DISP_CONTROL(rp)       SET_VAL(rp->disp_control,0)

#define DISP_SET_VPTS_ADJ_EN(rp)                                                \
	do                                                                              \
{                                                                               \
	SET_BIT(rp->pts_config,bDISP_PTS_CONFIG_ADJ_EN);                       \
}while(0);

#define DISP_CLR_VPTS_ADJ_EN(rp)                                                \
	do                                                                              \
{                                                                               \
	CLR_BIT(rp->pts_config,bDISP_PTS_CONFIG_ADJ_EN);                       \
}while(0);

// rVIDEO_ENABLE
#define DISP_VIDEO_ENABLE_P0(rp)                                                \
	do                                                                              \
{                                                                               \
	SET_BITS(rp->video_enable,vDISP_VIDEO_ENABLE_P0);                      \
}while(0);

#define DISP_VIDEO_DISABLE_P0(rp)                                               \
	do                                                                              \
{                                                                               \
	CLR_BITS(rp->video_enable,vDISP_VIDEO_ENABLE_P0);                      \
}while(0);

#define DISP_VIDEO_ENABLE_P1(rp)                                                \
	do                                                                              \
{                                                                               \
	SET_BITS(rp->video_enable,vDISP_VIDEO_ENABLE_P1);                      \
}while(0);  

#define DISP_VIDEO_DISABLE_P1(rp)                                               \
	do                                                                              \
{                                                                               \
	CLR_BITS(rp->video_enable,vDISP_VIDEO_ENABLE_P1);                      \
}while(0); 

#define bVPU_BUFF_STATE_DELAY     (22)
#define mVPU_BUFF_STATE_DELAY     (0xFF<<bVPU_BUFF_STATE_DELAY)

#define VPU_SET_BUFF_STATE_DELAY(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_BUFF_STATE_DELAY,value,bVPU_BUFF_STATE_DELAY)

#define bVPU_VPP_REQ_DATA_LEN     (0)
#define mVPU_VPP_REQ_DATA_LEN     (0x7FF<<bVPU_VPP_REQ_DATA_LEN)

#define VPU_VPP_SET_BUFFER_REQ_DATA_LEN(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_REQ_DATA_LEN, value,bVPU_VPP_REQ_DATA_LEN)

#define bVPU_SPP_REQ_DATA_LEN     (16)
#define mVPU_SPP_REQ_DATA_LEN     (0x7FF<<bVPU_SPP_REQ_DATA_LEN)

#define VPU_SPP_SET_BUFFER_REQ_DATA_LEN(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_SPP_REQ_DATA_LEN,value,bVPU_SPP_REQ_DATA_LEN)

//VPP_POSITION
#define bVPU_VPP_START_X          (0)
#define bVPU_VPP_START_Y          (16)

#define mVPU_VPP_START_X          (0x3FF<<bVPU_VPP_START_X)
#define mVPU_VPP_START_Y          (0x3FF<<bVPU_VPP_START_Y)

#define VPU_VPP_SET_START_X(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_START_X,value,bVPU_VPP_START_X)

#define VPU_VPP_SET_START_Y(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_START_Y,value,bVPU_VPP_START_Y)

#define bVPU_VPP_V_ZOOM           (0)
#define bVPU_VPP_H_ZOOM           (16)

#define mVPU_VPP_V_ZOOM           (0x03FF<<bVPU_VPP_V_ZOOM)
#define mVPU_VPP_H_ZOOM           (0x03FF<<bVPU_VPP_H_ZOOM)

#define VPU_VPP_SET_VZOOM(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_V_ZOOM,value,bVPU_VPP_V_ZOOM)

#define VPU_VPP_SET_HZOOM(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_H_ZOOM,value,bVPU_VPP_H_ZOOM)

#define bVPU_VPP_WIDTH            (0)
#define bVPU_VPP_HEIGHT           (16)

#define mVPU_VPP_WIDTH            (0x3FF<<bVPU_VPP_WIDTH)
#define mVPU_VPP_HEIGHT           (0x3FF<<bVPU_VPP_HEIGHT)

#define VPU_VPP_SET_WIDTH(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_WIDTH,value,bVPU_VPP_WIDTH)

#define VPU_VPP_SET_HEIGHT(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_HEIGHT,value,bVPU_VPP_HEIGHT)

#define bVPU_VPP_FIELD_START      (4)

#define VPU_VPP_SET_FIELD_START_MODE_FIELD(reg) \
	REG_SET_BIT(&(reg),bVPU_VPP_FIELD_START)

#define bVPU_VPP_V_DOWNSCALE      (2)
#define bVPU_VPP_H_DOWNSCALE      (3)

#define mVPU_VPP_V_DOWNSCALE      (0x01<<bVPU_VPP_V_DOWNSCALE)
#define mVPU_VPP_H_DOWNSCALE      (0x01<<bVPU_VPP_H_DOWNSCALE)

#define VPU_VPP_V_DOWNSCALE_ENABLE(reg) \
	REG_SET_BIT(&(reg),bVPU_VPP_V_DOWNSCALE)
#define VPU_VPP_V_DOWNSCALE_DISABLE(reg) \
	REG_CLR_BIT(&(reg),bVPU_VPP_V_DOWNSCALE)

#define VPU_VPP_H_DOWNSCALE_ENABLE(reg) \
	REG_SET_BIT(&(reg),bVPU_VPP_H_DOWNSCALE)
#define VPU_VPP_H_DOWNSCALE_DISABLE(reg) \
	REG_CLR_BIT(&(reg),bVPU_VPP_H_DOWNSCALE)

//VPP_SWITCH
#define bVPU_VPP_SWITCH_X         (0)
#define bVPU_VPP_SWITCH_Y         (10)

#define mVPU_VPP_SWITCH_X         (0x03FF<<bVPU_VPP_SWITCH_X) //¡¡[9 : 0]
#define mVPU_VPP_SWITCH_Y         (0x3FFFF<<bVPU_VPP_SWITCH_Y) // [ 27 : 10]

#define VPU_VPP_SET_SWITCH_X(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_SWITCH_X,value,bVPU_VPP_SWITCH_X)

#define VPU_VPP_SET_SWITCH_Y(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_SWITCH_Y,value,bVPU_VPP_SWITCH_Y)

#define bVPU_VPP_VT_PHASE_BIAS    (16)
#define bVPU_VPP_VB_PHASE_BIAS    (24)

#define mVPU_VPP_VT_PHASE_BIAS    (0xFF<<bVPU_VPP_VT_PHASE_BIAS)
#define mVPU_VPP_VB_PHASE_BIAS    (0xFF<<bVPU_VPP_VB_PHASE_BIAS)

#define VPU_VPP_SET_VT_PHASE(reg,value) \
	REG_SET_FIELD(&(reg), mVPU_VPP_VT_PHASE_BIAS,value,bVPU_VPP_VT_PHASE_BIAS)

#define VPU_VPP_SET_VB_PHASE(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_VB_PHASE_BIAS,value,bVPU_VPP_VB_PHASE_BIAS)

//VPP_LEN_PHASE
#define bVPU_VPP_REQ_LENGTH       (0)
#define bVPU_VPP_INTP_PHASE       (16)

#define mVPU_VPP_REQ_LENGTH       (0x01FF<<bVPU_VPP_REQ_LENGTH) //Ö»ÓÐ[8:0]
#define mVPU_VPP_INTP_PHASE       (0x00FF<<bVPU_VPP_INTP_PHASE)

#define VPU_VPP_SET_LINE_REQ_LENGTH(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_REQ_LENGTH,value,bVPU_VPP_REQ_LENGTH)

#define VPU_VPP_SET_INTP_PHASE(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_INTP_PHASE,value,bVPU_VPP_INTP_PHASE)

//MIX_CTRL
#define  bVPU_VPP_ALPHA           (1)
#define  mVPU_VPP_ALPHA           (0x7F<<bVPU_VPP_ALPHA)

#define VPU_VPP_SET_MIXWEIGHT(reg,value) \
	REG_SET_FIELD(&(reg),mVPU_VPP_ALPHA,value,bVPU_VPP_ALPHA)

//PHASE
#define VPU_VPP_SET_PHASE(reg,i,Value) \
	REG_SET_VAL(&(reg[i]),Value)

//BUFFER_CTRL2
#define bVPU_OSD_BUFF_LEN         (0)
#define bVPU_VPP_LOCK             (16)
#define bVPU_VPP_AV_MODE          (19)
#define bVPU_BUFF_STATE_DELAY     (22)

#define mVPU_OSD_BUFF_LEN         (0x3ff<<bVPU_OSD_BUFF_LEN)
#define mVPU_VPP_LOCK             (0x07<<bVPU_VPP_LOCK)
#define mVPU_VPP_AV_MODE          (0x01<<bVPU_VPP_AV_MODE)
#define mVPU_BUFF_STATE_DELAY     (0xFF<<bVPU_BUFF_STATE_DELAY)

#define VPU_VPP_PRI_PARAM(reg,v1,v2,v3) do{\
	REG_SET_FIELD(&(reg),mVPU_OSD_BUFF_LEN,v1,bVPU_OSD_BUFF_LEN);\
	REG_SET_FIELD(&(reg),mVPU_VPP_LOCK ,v2,bVPU_VPP_LOCK);\
	REG_SET_FIELD(&(reg),mVPU_BUFF_STATE_DELAY,v3,bVPU_BUFF_STATE_DELAY);\
}while(0)

#define VPU_VPP_BUFFER_PRI_LEVEL1(reg1,reg2)  do{\
	reg1 = 0x00800080;\
	VPU_VPP_PRI_PARAM(reg2,0x80,0x04,0x40);\
}while(0)

#define VPU_VPP_BUFFER_PRI_LEVEL2(reg1,reg2) do{\
	reg1 = 0x00800080;\
	VPU_VPP_PRI_PARAM(reg2,0x80,0x05,0x40);\
}while(0)

#define VPU_VPP_BUFFER_PRI_LEVEL3(reg1,reg2) do{\
	reg1 = 0x00800080;\
	VPU_VPP_PRI_PARAM(reg2,0x80,0x05,0x40);\
}while(0)

#define VPU_VPP_BUFFER_PRI_LEVEL4(reg1,reg2) do{\
	reg1 = 0x00800080;\
	VPU_VPP_PRI_PARAM(reg2,0x80,0x07,0x40);\
}while(0)

#endif /*__GX3110_SHOW_LOGO_REG_H__*/

