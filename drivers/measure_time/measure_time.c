#include "xparameters.h"
#include "xtmrctr.h"
#include "measure_time.h"

#define MEASURE_TIME_TMRCTR_DEVICE_ID XPAR_TMRCTR_0_DEVICE_ID
#define MEASURE_TIME_TMRCTR_NUM       1
#define MEASURE_TIME_TMRCTR_FREQ_HZ   XPAR_TMRCTR_0_CLOCK_FREQ_HZ

static XTmrCtr measure_time_timer;

void measure_time_init(void)
{
	XTmrCtr_Initialize(&measure_time_timer, MEASURE_TIME_TMRCTR_DEVICE_ID);
	XTmrCtr_SetOptions(&measure_time_timer, MEASURE_TIME_TMRCTR_NUM, XTC_AUTO_RELOAD_OPTION);
	XTmrCtr_Start(&measure_time_timer, MEASURE_TIME_TMRCTR_NUM);
}

u32 measure_time_start(void)
{
	return XTmrCtr_GetValue(&measure_time_timer, MEASURE_TIME_TMRCTR_NUM);
}

u32 measure_time_ticks_to_us(u32 ticks)
{
	return ticks / (MEASURE_TIME_TMRCTR_FREQ_HZ / 1000000u);
}

