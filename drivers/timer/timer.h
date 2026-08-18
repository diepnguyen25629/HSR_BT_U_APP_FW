#ifndef TIMER_H_
#define TIMER_H_

#define TMRCTR_DEVICE_ID    XPAR_TMRCTR_0_DEVICE_ID
#define TMRCTR_INTERRUPT_ID XPAR_MICROBLAZE_0_AXI_INTC_AXI_TIMER_0_INTERRUPT_INTR

#define TIMER_CNTR_0 0

#define TIMER_FREQ_HZ   XPAR_AXI_TIMER_0_CLOCK_FREQ_HZ
#define TIMER_PERIOD_MS 1
#define RESET_VALUE     (0xFFFFFFFF - (TIMER_FREQ_HZ / 1000 * TIMER_PERIOD_MS) + 1)

void timer_init(void);
void timer_intr_disable(void);
u32 get_tick_us(void);
u32 get_tick_ms(void);

#endif /* TIMER_H_ */
