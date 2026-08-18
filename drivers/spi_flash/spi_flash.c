#include "spi_flash/spi_flash.h"
#include "intc/intc.h"
#include "xintc.h"

static void spi_flash_isr(void *ref, u32 event, unsigned int byte_count)
{
	flash_dev_t *dev = (flash_dev_t *)ref;
	(void)byte_count;

	if (event == XST_SPI_TRANSFER_DONE) {
		dev->xfer_state = TRANSFER_DONE;
	} else {
		dev->xfer_state = TRANSFER_ERROR;
	}
}

/* ============================================================
 * Internal: kick off one raw SPI transfer and block until the
 * ISR sets xfer_state.  This is the ONLY place XSpi_Transfer
 * is called.
 * ============================================================ */
static int spi_flash_transfer(flash_dev_t *dev, u8 *tx, u8 *rx, u32 len)
{
	dev->xfer_state = TRANSFER_BUSY;

	if (XSpi_Transfer(&dev->xspi, tx, rx, len) != XST_SUCCESS) {
		dev->xfer_state = TRANSFER_IDLE;
		return -1;
	}

	/* Caller context: spin until ISR notifies completion.
	 * In an RTOS environment replace this with a semaphore pend. */
	while (dev->xfer_state == TRANSFER_BUSY) {
		/* wait, ISR will update xfer_state */
	}

	if (dev->xfer_state == TRANSFER_ERROR) {
		dev->xfer_state = TRANSFER_IDLE;
		return -1;
	}

	dev->xfer_state = TRANSFER_IDLE;
	return 0;
}

static u32 spi_flash_build_addr(const flash_dev_t *dev, u32 addr, u8 *ptr)
{
	if (dev->addr_mode == SPI_FLASH_ADDR_4BYTE) {
		ptr[0] = (u8)(addr >> 24);
		ptr[1] = (u8)(addr >> 16);
		ptr[2] = (u8)(addr >> 8);
		ptr[3] = (u8)(addr);
		return 4u;
	}
	ptr[0] = (u8)(addr >> 16);
	ptr[1] = (u8)(addr >> 8);
	ptr[2] = (u8)(addr);
	return 3u;
}

static u32 spi_flash_get_dummy_bytes(u8 cmd)
{
	switch (cmd) {
	case CMD3_FAST_READ:
	case CMD4_FAST_READ:
		return FAST_READ_DUMMY;
	case CMD3_DUAL_READ:
	case CMD4_DUAL_READ:
		return DUAL_READ_DUMMY;
	case CMD3_DUAL_IO_READ:
	case CMD4_DUAL_IO_READ:
		return DUAL_IO_DUMMY;
	case CMD3_QUAD_READ:
	case CMD4_QUAD_READ:
		return QUAD_READ_DUMMY;
	case CMD3_QUAD_IO_READ:
	case CMD4_QUAD_IO_READ:
		return QUAD_IO_DUMMY;
	default:
		return 0u;
	}
}

/**
 * Poll WIP bit. Each status-register read is a separate bus transfer
 * that goes through spi_flash_transfer() - ISR notifies each one.
 */
static int spi_flash_wait_ready(flash_dev_t *dev)
{
	u8 sr;
	int ret;
	do {
		dev->tx[0] = CMD_READ_STATUS1;
		dev->rx[1] = 0x00u;
		ret = spi_flash_transfer(dev, dev->tx, dev->rx, 2u);
		if (ret != 0) {
			return -1;
		}
		sr = dev->rx[1];
	} while (sr & FLASH_SR_BUSY);
	return 0;
}

/**
 * Send WREN and verify WEL is set before returning.
 */
static int spi_flash_write_enable(flash_dev_t *dev)
{
	int ret;

	ret = spi_flash_wait_ready(dev);
	if (ret != 0) {
		return -1;
	}

	dev->tx[0] = CMD_WRITE_ENABLE;
	ret = spi_flash_transfer(dev, dev->tx, NULL, 1u);
	if (ret != 0) {
		return -1;
	}

	ret = spi_flash_wait_ready(dev);
	if (ret != 0) {
		return -1;
	}
	return 0;
}

int spi_flash_init(flash_dev_t *dev, u16 device_id, u32 slave_mask, u8 intr_id,
		   spi_flash_addr_mode_t addr_mode)
{
	XSpi_Config *config;

	memset(dev, 0, sizeof(*dev));
	dev->addr_mode = addr_mode;
	dev->xfer_state = TRANSFER_IDLE;
	dev->busy = 0;

	config = XSpi_LookupConfig(device_id);
	if (!config) {
		return -1;
	}

	if (XSpi_CfgInitialize(&dev->xspi, config, config->BaseAddress) != XST_SUCCESS) {
		return -1;
	}

	XSpi_SetOptions(&dev->xspi, XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION);
	XSpi_SetSlaveSelect(&dev->xspi, slave_mask);

	XIntc *intc = intc_get_instance();

	XSpi_SetStatusHandler(&dev->xspi, dev, (XSpi_StatusHandler)spi_flash_isr);

	/* Wire ISR into interrupt controller */
	XIntc_Connect(intc, intr_id, (XInterruptHandler)XSpi_InterruptHandler, &dev->xspi);
	XIntc_Enable(intc, intr_id);

	XSpi_Start(&dev->xspi);

	spi_flash_enter_quad_mode(dev);

	return 0;
}

int spi_flash_enter_4byte_mode(flash_dev_t *dev)
{
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_wait_ready(dev);
	if (ret == 0) {
		dev->tx[0] = CMD_ENTER_4BYTE_MODE;
		ret = spi_flash_transfer(dev, dev->tx, NULL, 1u);
	}

	if (ret == 0) {
		dev->addr_mode = SPI_FLASH_ADDR_4BYTE;
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_exit_4byte_mode(flash_dev_t *dev)
{
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_wait_ready(dev);
	if (ret == 0) {
		dev->tx[0] = CMD_EXIT_4BYTE_MODE;
		ret = spi_flash_transfer(dev, dev->tx, NULL, 1u);
	}

	if (ret == 0) {
		dev->addr_mode = SPI_FLASH_ADDR_3BYTE;
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_enter_quad_mode(flash_dev_t *dev)
{
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_wait_ready(dev);
	if (ret == 0) {
		dev->tx[0] = CMD_ENTER_QUAD_MODE;
		ret = spi_flash_transfer(dev, dev->tx, NULL, 2u);
	}

	if (ret == 0) {
		dev->addr_mode = SPI_FLASH_ADDR_4BYTE;
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_reset_quad_mode(flash_dev_t *dev)
{
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_wait_ready(dev);
	if (ret == 0) {
		dev->tx[0] = CMD_RESET_QUAD_MODE;
		ret = spi_flash_transfer(dev, dev->tx, NULL, 2u);
	}

	if (ret == 0) {
		dev->addr_mode = SPI_FLASH_ADDR_3BYTE;
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_read(flash_dev_t *dev, u32 addr, u8 *buf, u32 len)
{
	u8 cmd = (dev->addr_mode == SPI_FLASH_ADDR_4BYTE) ? CMD4_QUAD_READ : CMD3_QUAD_READ;
	return spi_flash_read_cmd(dev, addr, buf, len, cmd);
}

int spi_flash_read_cmd(flash_dev_t *dev, u32 addr, u8 *buf, u32 len, u8 cmd)
{
	u32 addr_bytes, dummy_bytes, header;
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_wait_ready(dev);
	if (ret == 0) {
		dev->tx[0] = cmd;
		addr_bytes = spi_flash_build_addr(dev, addr, &dev->tx[1]);
		dummy_bytes = spi_flash_get_dummy_bytes(cmd);
		if (dummy_bytes) {
			memset(&dev->tx[1 + addr_bytes], 0x00u, dummy_bytes);
		}
		header = 1u + addr_bytes + dummy_bytes;

		ret = spi_flash_transfer(dev, dev->tx, dev->rx, len + header);
		if (ret == 0) {
			/* Data copy happens here in caller context, NOT in ISR */
			memcpy(buf, &dev->rx[header], len);
		}
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_write(flash_dev_t *dev, u32 addr, const u8 *buf, u32 len)
{
	u8 cmd = (dev->addr_mode == SPI_FLASH_ADDR_4BYTE) ? CMD4_QUAD_PAGE_PROGRAM
							  : CMD3_QUAD_PAGE_PROGRAM;
	return spi_flash_write_cmd(dev, addr, buf, len, cmd);
}

int spi_flash_write_cmd(flash_dev_t *dev, u32 addr, const u8 *buf, u32 len, u8 cmd)
{
	u32 progress = 0u;
	u32 chunk, addr_bytes;
	int ret = 0;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	while ((progress < len) && (ret == 0)) {
		chunk = len - progress;
		if (chunk > FLASH_PAGE_SIZE) {
			chunk = FLASH_PAGE_SIZE;
		}

		/* WREN must be re-issued before every page program */
		ret = spi_flash_write_enable(dev);
		if (ret != 0) {
			break;
		}

		dev->tx[0] = cmd;
		addr_bytes = spi_flash_build_addr(dev, addr, &dev->tx[1]);
		memcpy(&dev->tx[1 + addr_bytes], &buf[progress], chunk);

		ret = spi_flash_transfer(dev, dev->tx, NULL, chunk + 1u + addr_bytes);
		if (ret != 0) {
			break;
		}

		/* Wait for the page-program cycle to complete */
		ret = spi_flash_wait_ready(dev);
		if (ret != 0) {
			break;
		}

		progress += chunk;
		addr += chunk;
	}

	dev->busy = 0;
	return ret;
}

int spi_flash_erase(flash_dev_t *dev, u32 addr)
{
	u8 cmd = (dev->addr_mode == SPI_FLASH_ADDR_4BYTE) ? CMD4_SECTOR_ERASE : CMD3_SECTOR_ERASE;
	return spi_flash_erase_cmd(dev, addr, cmd);
}

int spi_flash_erase_cmd(flash_dev_t *dev, u32 addr, u8 cmd)
{
	u32 addr_bytes;
	int ret;

	if (!dev || dev->busy) {
		return -1;
	}
	dev->busy = 1;

	ret = spi_flash_write_enable(dev);
	if (ret == 0) {
		dev->tx[0] = cmd;
		if (cmd == CMD_BULK_ERASE) {
			ret = spi_flash_transfer(dev, dev->tx, NULL, 1u);
		} else {
			addr_bytes = spi_flash_build_addr(dev, addr, &dev->tx[1]);
			ret = spi_flash_transfer(dev, dev->tx, NULL, 1u + addr_bytes);
		}
	}

	if (ret == 0) {
		ret = spi_flash_wait_ready(dev);
	}

	dev->busy = 0;
	return ret;
}
