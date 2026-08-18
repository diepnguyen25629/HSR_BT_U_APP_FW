#include <xparameters.h>
#include "intc/intc.h"
#include "iic.h"
#include "xil_io.h"
#include "xil_printf.h"
#include "xil_assert.h"

#define REG_CR         0x00
#define REG_SR         0x04
#define REG_TX_DATA    0x08
#define REG_RX_DATA    0x0C
#define REG_SLAVE_ADDR 0x10
#define REG_ISR        0x14
#define REG_IER        0x18
#define REG_SCL_FREQ   0x1C

#define CR_EN    (1 << 0)
#define CR_START (1 << 1)
#define CR_STOP  (1 << 2)
#define CR_RSTA  (1 << 3)
#define CR_RW    (1 << 4)
#define CR_TXAK  (1 << 5)

#define ISR_ARB_LOST (1 << 0)
#define ISR_TX_ERROR (1 << 1)
#define ISR_TX_DONE  (1 << 2)
#define ISR_RX_DONE  (1 << 3)
#define ISR_BUS_IDLE (1 << 4)
#define ISR_ALL      0x1F

#define IIC_FREQ_DEFAULT 300000u
#define IIC_TIMEOUT_CNT  1000000

#define IIC_WR(dev, off, v) Xil_Out32((dev)->base_addr + (off), (u32)(v))
#define IIC_RD(dev, off)    Xil_In32((dev)->base_addr + (off))

struct iic_dev iic_bus[IIC_NUM_BUS] = {
	{IIC_BASE_0, IIC_INTC_ID_0, 0, 0, 0, 0, 0},
};

static void iic_clear_flags(struct iic_dev *dev)
{
	dev->flag_tx_done = 0;
	dev->flag_rx_done = 0;
	dev->flag_bus_idle = 0;
	dev->flag_error = 0;
}

static void iic_handler(void *arg)
{
	struct iic_dev *dev = (struct iic_dev *)arg;
	u32 isr = IIC_RD(dev, REG_ISR);
	IIC_WR(dev, REG_ISR, isr); /* write-to-clear */

	if (isr & (ISR_TX_ERROR | ISR_ARB_LOST)) {
		dev->flag_error = 1;
	}
	if (isr & ISR_TX_DONE) {
		dev->flag_tx_done = 1;
	}
	if (isr & ISR_RX_DONE) {
		dev->flag_rx_done = 1;
	}
	if (isr & ISR_BUS_IDLE) {
		dev->flag_bus_idle = 1;
	}
}

static int iic_wait(struct iic_dev *dev, volatile u8 *flag)
{
	while (1) {
		if (dev->flag_error) {
			dev->flag_error = 0;
			return -1;
		}
		if (*flag) {
			*flag = 0;
			return 0;
		}
	}
	return -1;
}

int iic_set_scl_freq(struct iic_dev *dev, u32 freq_hz)
{
	dev->freq = freq_hz;
	iic_wait(dev, &dev->flag_bus_idle);
	IIC_WR(dev, REG_SCL_FREQ, freq_hz);
	return 0;
}

void iic_init(struct iic_dev *dev)
{
	IIC_WR(dev, REG_ISR, ISR_ALL); /* clear any stale interrupts */
	IIC_WR(dev, REG_IER, ISR_ALL); /* enable all interrupt sources */
	dev->freq = IIC_FREQ_DEFAULT;
	IIC_WR(dev, REG_SCL_FREQ, IIC_FREQ_DEFAULT);
	IIC_WR(dev, REG_CR, CR_EN);

	XIntc *intc = intc_get_instance();
	Xil_AssertVoid(XIntc_Connect(intc, dev->intr_id, (XInterruptHandler)iic_handler, dev) ==
		       XST_SUCCESS);
	XIntc_Enable(intc, dev->intr_id);
}

void iic_ext_init(void)
{
	for (int i = 0; i < IIC_NUM_BUS; i++) {
		iic_init(&iic_bus[i]);
	}
}

int iic_master_send(struct iic_dev *dev, u8 slave_addr, const u8 *buf, u32 len)
{
	if (len == 0) {
		return 0;
	}

	iic_clear_flags(dev);
	IIC_WR(dev, REG_ISR, ISR_ALL);
	IIC_WR(dev, REG_SLAVE_ADDR, slave_addr);
	IIC_WR(dev, REG_TX_DATA, buf[0]);
	IIC_WR(dev, REG_CR, CR_EN | CR_START);

	/* Load remaining bytes into TX FIFO, then wait once for all to complete */
	for (u32 i = 1; i < len; i++) {
		/* if (iic_wait(dev, &dev->flag_tx_done)) return -1; */
		IIC_WR(dev, REG_TX_DATA, buf[i]);
	}

	if (iic_wait(dev, &dev->flag_tx_done)) {
		return -1;
	}

	IIC_WR(dev, REG_CR, CR_EN | CR_STOP);
	return iic_wait(dev, &dev->flag_bus_idle);
}

int iic_master_recv(struct iic_dev *dev, u8 slave_addr, u8 *buf, u32 len)
{
	if (len == 0) {
		return 0;
	}

	iic_clear_flags(dev);
	IIC_WR(dev, REG_ISR, ISR_ALL);
	IIC_WR(dev, REG_SLAVE_ADDR, slave_addr);
	IIC_WR(dev, REG_CR, CR_EN | CR_START | CR_RW | (len == 1 ? CR_TXAK : 0));

	for (u32 i = 0; i < len; i++) {
		if (iic_wait(dev, &dev->flag_rx_done)) {
			return -1;
		}
		buf[i] = (u8)(IIC_RD(dev, REG_RX_DATA) & 0xFF);
		if (i < len - 1) {
			IIC_WR(dev, REG_CR, CR_EN | CR_RW | (i == len - 2 ? CR_TXAK : 0));
		}
	}

	IIC_WR(dev, REG_CR, CR_EN | CR_STOP);
	return iic_wait(dev, &dev->flag_bus_idle);
}

u8 iic_get_num_bus(void)
{
	return IIC_NUM_BUS;
}
