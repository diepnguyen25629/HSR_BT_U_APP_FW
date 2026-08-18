#include "fpga_register/fpga_reg_cfg.h"
#include "spectrometer.h"
#include "obp_protocol.h"
#include "xil_io.h"
#include "xil_assert.h"
#include "xil_printf.h"
#include "measure_time/measure_time.h"
#include "intc/intc.h"

#define FIFO_BASE 0x80000000

/* Set to 1 to print how long spec_rdy wait / FIFO readout / total acquisition take. */
#define SPECTROMETER_PROFILE 1

/* Register offsets */
#define FIFO_ISR  0x00 /* Interrupt Status */
#define FIFO_IER  0x04 /* Interrupt Enable */
#define FIFO_TDFR 0x08 /* TX FIFO Reset */
#define FIFO_TDFV 0x0C /* TX FIFO Vacancy */
#define FIFO_TDFD 0x10 /* TX FIFO Data (write) */
#define FIFO_TLF  0x14 /* TX Length FIFO */
#define FIFO_RDFR 0x18 /* RX FIFO Reset */
#define FIFO_RDFO 0x1C /* RX FIFO Occupancy */
#define FIFO_RDFD 0x20 /* RX FIFO Data (read) */
#define FIFO_RLF  0x24 /* RX Length FIFO */
#define FIFO_SRR  0x28 /* Reset Register */

static volatile u8 spec_rdy_flag;

static void spectrometer_read_enable(void)
{
	fpga_reg_write(FPGA_READ_SPEC_EN, GET_SPECTRUM);
}

static void spectrometer_read_disable(void)
{
	fpga_reg_write(FPGA_READ_SPEC_EN, STOP_GET_SPECTRUM);
}

static void spectrometer_spec_rdy_handler(void *InstancePtr)
{
	spec_rdy_flag = 1;
}

void spectrometer_init(void)
{
	XIntc *intc = intc_get_instance();

	Xil_AssertVoid(XIntc_Connect(intc, SPECTROMETER_SPEC_RDY_INTR_ID,
				     (XInterruptHandler)spectrometer_spec_rdy_handler,
				     (void *)0) == XST_SUCCESS);
	XIntc_Enable(intc, SPECTROMETER_SPEC_RDY_INTR_ID);
}

void spectrometer_acquire_data(u8 *buf)
{
	u32 rx_len;
	u32 buf_index = 0;
	u32 word_count;
	u32 *pixel_buf = (u32 *)(buf + PROTOCOL_META_LEN);

	meta_data meta = {0};
#if SPECTROMETER_PROFILE
	u32 t_start, t_wait_done, t_read_done, t1, t2, t3;

	t_start = measure_time_start();
#endif

	spectrometer_read_enable();
	spec_rdy_flag = 0;

	/* Get spectrum count */
	meta.spectrum_count = fpga_reg_read(FPGA_SPECCOUNT);

	/* Get Tick Count value */
	meta.tick_count_low = fpga_reg_read(FPGA_TICKCOUNT_LOW);
	meta.tick_count_high = fpga_reg_read(FPGA_TICKCOUNT_HIGH);

	/* Get integration time */
	meta.integration_time = fpga_reg_read(FPGA_INTEGTIME);

	/* Get trigger mode */
	meta.triggermode = fpga_reg_read(FPGA_TRIGGERMODE);
	memcpy(buf, &meta, PROTOCOL_META_LEN);

	while (!spec_rdy_flag) {
	};
#if SPECTROMETER_PROFILE
	t_wait_done = measure_time_start();
#endif

	while (Xil_In32(FIFO_BASE + FIFO_RDFO)) {
		rx_len = Xil_In32(FIFO_BASE + FIFO_RLF);
		word_count = rx_len / 4;

		for (u32 i = 0; i < word_count; i++) {
			*(pixel_buf + buf_index) = Xil_In16(FIFO_BASE + FIFO_RDFD);
			buf_index++;
		}
	}
#if SPECTROMETER_PROFILE
	t_read_done = measure_time_start();

	t1 = measure_time_ticks_to_us(t_wait_done - t_start);
	t2 = measure_time_ticks_to_us(t_read_done - t_wait_done);
	t3 = measure_time_ticks_to_us(t_read_done - t_start);

	xil_printf("[SPECTRO] wait=%luus fifo_read=%luus total=%luus (%lu pixels)\r\n",
		   (unsigned long)t1, (unsigned long)t2, (unsigned long)t3, (unsigned long)buf_index);
#endif

	spectrometer_read_disable();
}
