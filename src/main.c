#include <stdio.h>
#include <xil_types.h>
#include <xil_assert.h>
#include "platform.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xparameters.h"
#include "xhwicap.h"
#include "uart/uart.h"
#include "intc/intc.h"
#include "ievent.h"
#include "isystime.h"
#include "hwicap/hwicap.h"
#include "flash_app.h"
#include "spi_flash/spi_flash.h"
#include "fal/fal.h"
#include "ota.h"
#include "external_peripherals/gpio.h"
#include "external_peripherals/iic.h"
#include "usb_fifo/usb_fifo.h"
#include "spectrometer.h"
#include "timer/watchdog.h"
#include "timer/timer.h"
#include "temperature/temperature.h"
#include "measure_time/measure_time.h"

wdt_handle_t wdt;

void assert_failed_callback(const char8 *File, s32 Line)
{
	xil_printf("ASSERT FAILED: %s:%d\r\n", File, Line);
}

int main(void)
{
	uint32_t rs232_baudrate;
	Xil_AssertWait = 0;

	init_platform();
	ievent_loop_create();
	/* isystime_init(1000); */
	Xil_AssertSetCallback((Xil_AssertCallback)assert_failed_callback);
	intc_init();
	measure_time_init();
	usb_fifo_init();
	/* timer_init(); */
	flash_init();
	spectrometer_init();
	flash_get(ID_RS232_BAUDRATE, &rs232_baudrate, sizeof(uint32_t));
	uart_init(rs232_baudrate, UART_TIMEOUT(rs232_baudrate));
	gpio_init();
	iic_ext_init();
	temperature_init();
	hwicap_init();
	/* wdt_init(&wdt, WDT_DEVICE_ID); */

	while (1) {
		ievent_loop_run();
		/* isystime_process(); */
		/* wdt_kick(&wdt); */
	}

	cleanup_platform();
	return 0;
}
