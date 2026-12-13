/* Define to prevent recursive inclusion */
#ifndef __RTC_H__
#define __RTC_H__
void gx_rtc_delay_ms(unsigned int  ms);
void gx_rtc_delay_us(unsigned int  us);
/* Cooperation with C and C++ */
#ifdef __cplusplus
extern "C" {
#endif


typedef enum RTC_ClockFrequency_e {
	RTC_CLOCK_4MHZ    = 40,
	RTC_CLOCK_8MHZ    = 60,
	RTC_CLOCK_13_5MHZ = 135,
	RTC_CLOCK_16MHZ   = 160,
	RTC_CLOCK_27MHZ   = 270
}RTC_ClockFrequency_t;

typedef enum RTC_Alarm_e {
	GXRTC_ALARM_ONE = 0,
	GXRTC_ALARM_TWO
}RTC_Alarm_t;

typedef struct RtcDateTime_s {
    unsigned long  TmYear;  // 年,BCD码
    unsigned short TmMonth; // 月,BCD码
    unsigned short TmDay;   // 日,BCD码
    unsigned short TmWeek;  // 周,BCD码
    unsigned short TmHour;  // 时,BCD码
    unsigned short TmMin;   // 分,BCD码
    unsigned short TmSec;   // 秒,BCD码
    unsigned short TmMs;    // 毫秒,DEC值
    unsigned short TmUs;    // 微秒,DEC值
}RtcDateTime_t;

typedef struct GXRTC_AlarmMask_s {
	unsigned char AlarmMaskYear;
	unsigned char AlarmMaskMonth;
	unsigned char AlarmMaskDay;
	unsigned char AlarmMaskWeek;
	unsigned char AlarmMaskHour;
	unsigned char AlarmMaskMin;
	unsigned char AlarmMaskSec;
	unsigned char AlarmMaskMs;
	unsigned char AlarmMaskUs;
}GXRTC_AlarmMask_t;

extern unsigned long g_start_time ;

extern void   rtc_init(void);

extern unsigned char bcd_to_decimal(unsigned char bcd);

extern unsigned long gxos_get_rtc_time_ms(void);
extern unsigned long gxos_get_rtc_time_us(void);

extern void rtc_start(RTC_ClockFrequency_t Clock,
			  unsigned char CtrIntEnable,
			  unsigned char Alarm1IntEnable,
			  unsigned char Alarm2IntEnable);

extern void rtc_clock_start(void);

extern void rtc_clock_stop(void);

extern int timer_timeout(unsigned int startticks, int timeout);
extern void rtc_clock_set(unsigned long time_duration);

extern void rtc_clock_get(unsigned long *time_duration);

extern void rtc_time_start(void);

extern void rtc_time_stop(void);

extern void rtc_time_write(RtcDateTime_t *DateTime);

extern void rtc_time_read(RtcDateTime_t *DateTime);

extern void rtc_alarm_start(RTC_Alarm_t Alarm);

extern void rtc_alarm_stop(RTC_Alarm_t Alarm);

extern void rtc_alarm_mask(RTC_Alarm_t Alarm,GXRTC_AlarmMask_t *Mask);

extern void rtc_alarm_write(RTC_Alarm_t Alarm,RtcDateTime_t *DateTime);

extern void rtc_alarm_read(RTC_Alarm_t Alarm,RtcDateTime_t *DateTime);

extern unsigned long get_timer(unsigned long base);

#ifdef __cplusplus
}
#endif

#endif

