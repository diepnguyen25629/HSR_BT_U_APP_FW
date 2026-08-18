#include "external_peripherals/spi.h"
#include "intc/intc.h"
#include "xil_assert.h"

typedef struct {
	u16 device_id;
	u8 intr_id;
} spi_hw_cfg_t;

static const spi_hw_cfg_t spi_hw_cfg[SPI_NUM_BUS] = {{XPAR_SPI_0_DEVICE_ID,
						      /* XPAR_INTC_0_SPI_0_VEC_ID */
						      0}};

struct spi_dev spi_dev[SPI_NUM_BUS];

static void spi_status_handler(void *callback_ref, u32 status_event, unsigned int byte_count)
{
	struct spi_dev *dev = (struct spi_dev *)callback_ref;

	if (status_event == XST_SPI_TRANSFER_DONE) {
		dev->tx_rx_complete = 1;
	} else {
		dev->transfer_error = 1;
	}
}

static void _spi_init(struct spi_dev *dev, u16 device_id, u8 intr_id)
{
	dev->tx_rx_complete = 0;
	dev->transfer_error = 0;

	Xil_AssertVoid(XSpi_Initialize(&dev->xspi, device_id) == XST_SUCCESS);
	Xil_AssertVoid(XSpi_SelfTest(&dev->xspi) == XST_SUCCESS);

	XIntc *intc_instance = intc_get_instance();

	Xil_AssertVoid(XIntc_Connect(intc_instance, intr_id,
				     (XInterruptHandler)XSpi_InterruptHandler,
				     (void *)&dev->xspi) == XST_SUCCESS);

	XIntc_Enable(intc_instance, intr_id);

	XSpi_SetStatusHandler(&dev->xspi, (void *)dev, (XSpi_StatusHandler)spi_status_handler);

	Xil_AssertVoid(XSpi_SetOptions(&dev->xspi, XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION) ==
		       XST_SUCCESS);

	XSpi_Start(&dev->xspi);
}

void spi_ext_init(void)
{
	for (int i = 0; i < SPI_NUM_BUS; i++) {
		_spi_init(&spi_dev[i], spi_hw_cfg[i].device_id, spi_hw_cfg[i].intr_id);
	}
}

int spi_transfer(u8 bus_id, u8 slave_id, u8 *p_tx, u8 *p_rx, unsigned int size)
{
	struct spi_dev *dev;
	u32 slave_mask;

	if (bus_id >= SPI_NUM_BUS) {
		return -1;
	}
	if (slave_id >= SPI_NUM_SLAVE) {
		return -1;
	}

	dev = &spi_dev[bus_id];
	slave_mask = (1U << slave_id);

	if (XSpi_SetSlaveSelect(&dev->xspi, slave_mask) != XST_SUCCESS) {
		return -1;
	}

	dev->tx_rx_complete = 0;
	dev->transfer_error = 0;

	if (XSpi_Transfer(&dev->xspi, p_tx, p_rx, size) != XST_SUCCESS) {
		return -1;
	}

	while ((!dev->tx_rx_complete) && (!dev->transfer_error)) {
	}

	if (dev->transfer_error) {
		dev->transfer_error = 0;
		return -1;
	}

	return 0;
}

u8 spi_get_num_bus(void)
{
	return (u8)SPI_NUM_BUS;
}

u8 spi_get_num_slave(void)
{
	return (u8)SPI_NUM_SLAVE;
}
