#include "xparameters.h"
#include "xtmrctr.h"
#include "xil_exception.h"
#include "xintc.h"
#include "xil_assert.h"
#include <stdio.h>
#include "timer.h"
#include "intc/intc.h"
#include "isystime.h"
#include "uart/uart.h"

static void timer_counter_handler(void *callback_ref, u8 tmr_ctr_num);

static XTmrCtr timer_counter_inst;

static volatile u32 timer_expired;

void timer_init(void)
{
	Xil_AssertVoid(XTmrCtr_Initialize(&timer_counter_inst, TMRCTR_DEVICE_ID) == XST_SUCCESS);
	Xil_AssertVoid(XTmrCtr_SelfTest(&timer_counter_inst, TIMER_CNTR_0) == XST_SUCCESS);

	XIntc *intc = intc_get_instance();

	Xil_AssertVoid(XIntc_Connect(intc, TMRCTR_INTERRUPT_ID,
				     (XInterruptHandler)XTmrCtr_InterruptHandler,
				     (void *)&timer_counter_inst) == XST_SUCCESS);

	XIntc_Enable(intc, TMRCTR_INTERRUPT_ID);

	XTmrCtr_SetHandler(&timer_counter_inst, timer_counter_handler, &timer_counter_inst);

	XTmrCtr_SetOptions(&timer_counter_inst, TIMER_CNTR_0,
			   XTC_INT_MODE_OPTION | XTC_AUTO_RELOAD_OPTION);

	XTmrCtr_SetResetValue(&timer_counter_inst, TIMER_CNTR_0, RESET_VALUE);

	XTmrCtr_Start(&timer_counter_inst, TIMER_CNTR_0);
}

static void timer_counter_handler(void *callback_ref, u8 tmr_ctr_num)
{
	XTmrCtr *instance_ptr = (XTmrCtr *)callback_ref;

	isystime_handler();

	if (XTmrCtr_IsExpired(instance_ptr, tmr_ctr_num)) {
		timer_expired++;
	}
}

void timer_intr_disable(void)
{
	XIntc *intc = intc_get_instance();
	XIntc_Disable(intc, TMRCTR_INTERRUPT_ID);
}

u32 get_tick_us(void)
{
	u32 ms, sub_us;
	ms = timer_expired;
	sub_us = (XTmrCtr_GetValue(&timer_counter_inst, 0) - (u32)RESET_VALUE) /
		 (XPAR_TMRCTR_0_CLOCK_FREQ_HZ / 1000000u);
	return ms * 1000u + sub_us;
}

u32 get_tick_ms(void)
{
	return timer_expired;
}
