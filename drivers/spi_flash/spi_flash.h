#ifndef SPI_FLASH_H
#define SPI_FLASH_H

#include "xspi.h"
#include "xintc.h"
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPI_DEVICE_ID XPAR_SPI_0_DEVICE_ID
#define SPI_INTR_ID   XPAR_MICROBLAZE_0_AXI_INTC_EXTERNAL_CONTROLLER_AXI_QUAD_SPI_0_IP2INTC_IRPT_INTR
#define SPI_SELECT    0x01

/* ============================================================
 * Commands 3-byte address
 * ============================================================ */
#define CMD3_READ              0x03u
#define CMD3_FAST_READ         0x0Bu
#define CMD3_DUAL_READ         0x3Bu
#define CMD3_DUAL_IO_READ      0xBBu
#define CMD3_QUAD_READ         0x6Bu
#define CMD3_QUAD_IO_READ      0xEBu
#define CMD3_PAGE_PROGRAM      0x02u
#define CMD3_QUAD_PAGE_PROGRAM 0x32u
#define CMD3_SECTOR_ERASE      0x20u /* 4 KB  */
#define CMD3_BLOCK_ERASE_32K   0x52u /* 32 KB */
#define CMD3_BLOCK_ERASE_64K   0xD8u /* 64 KB */

/* ============================================================
 * Commands 4-byte address
 * ============================================================ */
#define CMD4_READ              0x13u
#define CMD4_FAST_READ         0x0Cu
#define CMD4_DUAL_READ         0x3Cu
#define CMD4_DUAL_IO_READ      0xBCu
#define CMD4_QUAD_READ         0x6Cu
#define CMD4_QUAD_IO_READ      0xECu
#define CMD4_PAGE_PROGRAM      0x12u
#define CMD4_QUAD_PAGE_PROGRAM 0x34u
#define CMD4_SECTOR_ERASE      0x21u /* 4 KB  */
#define CMD4_BLOCK_ERASE_32K   0x5Cu /* 32 KB */
#define CMD4_BLOCK_ERASE_64K   0xDCu /* 64 KB */

#define CMD_WRITE_ENABLE     0x06u
#define CMD_WRITE_DISABLE    0x04u
#define CMD_READ_STATUS1     0x05u
#define CMD_BULK_ERASE       0xC7u
#define CMD_ENTER_4BYTE_MODE 0xB7u
#define CMD_EXIT_4BYTE_MODE  0xE9u
#define CMD_RESET_ENABLE     0x66u
#define CMD_RESET            0x99u
#define CMD_ENTER_QUAD_MODE  0x35u
#define CMD_RESET_QUAD_MODE  0xF5u
/* ============================================================
 * Status register bits
 * ============================================================ */
#define FLASH_SR_BUSY        0x01u /* bit 0: device busy   */
#define FLASH_SR_WEL         0x02u /* bit 1: write enabled */

/* ============================================================
 * Dummy bytes per read command
 * ============================================================ */
#define FAST_READ_DUMMY 8u
#define DUAL_READ_DUMMY 8u
#define DUAL_IO_DUMMY   8u
#define QUAD_READ_DUMMY 4u
#define QUAD_IO_DUMMY   10u

/* ============================================================
 * Buffer sizes
 * ============================================================ */
#if ENABLE_FLASH_VERIFY
#define FLASH_PAGE_SIZE     256u
#define FLASH_MAX_READ_SIZE 4096u /* max bytes per spi_flash_read_cmd() call */
#define FLASH_TX_BUF_SIZE   (15u + FLASH_MAX_READ_SIZE) /* 15 = 1 cmd + 4 addr + 10 QUAD_IO_DUMMY */
#define FLASH_RX_BUF_SIZE   FLASH_TX_BUF_SIZE
#else
#define FLASH_PAGE_SIZE     256u
#define FLASH_MAX_READ_SIZE 256u /* max bytes per spi_flash_read_cmd() call */
#define FLASH_TX_BUF_SIZE   (15u + FLASH_MAX_READ_SIZE) /* 15 = 1 cmd + 4 addr + 10 QUAD_IO_DUMMY */
#define FLASH_RX_BUF_SIZE   FLASH_TX_BUF_SIZE
#endif
/* ============================================================
 * Types
 * ============================================================ */
typedef enum {
	SPI_FLASH_ADDR_3BYTE = 3,
	SPI_FLASH_ADDR_4BYTE = 4,
} spi_flash_addr_mode_t;

typedef enum {
	TRANSFER_IDLE = 0,
	TRANSFER_BUSY,
	TRANSFER_DONE,
	TRANSFER_ERROR,
} spi_transfer_state_t;

typedef struct {
	XSpi xspi;
	spi_flash_addr_mode_t addr_mode;
	int busy; /* 1 = public API call in progress  */

	/* Written ONLY by ISR, read by spi_flash_wait_transfer() */
	volatile spi_transfer_state_t xfer_state;

	u8 tx[FLASH_TX_BUF_SIZE];
	u8 rx[FLASH_RX_BUF_SIZE];
} flash_dev_t;

/* ============================================================
 * Init
 * ============================================================ */

/**
 * @brief Initialise the SPI flash driver and connect its ISR.
 *
 * The ISR only sets xfer_state to DONE or ERROR � no heavy work inside it.
 * All sequencing (wait-ready, WREN, data copy �) happens in the caller context.
 *
 * @param dev        Driver instance to initialise.
 * @param device_id  XSpi hardware device-ID from xparameters.h.
 * @param slave_mask Slave-select bit mask.
 * @param intc       Pointer to the already-initialised XIntc instance.
 * @param intr_id    SPI interrupt vector ID from xparameters.h.
 * @param addr_mode  SPI_FLASH_ADDR_3BYTE or SPI_FLASH_ADDR_4BYTE.
 * @return 0 on success, -1 on failure
 */
int spi_flash_init(flash_dev_t *dev, u16 device_id, u32 slave_mask, u8 intr_id,
		   spi_flash_addr_mode_t addr_mode);

/* ============================================================
 * Public API synchronous from the caller's perspective:
 *   - kick off transfer (XSpi_Transfer)
 *   - yield/wait until ISR signals completion
 *   - handle result, then return
 * ============================================================ */

int spi_flash_enter_4byte_mode(flash_dev_t *dev);
int spi_flash_exit_4byte_mode(flash_dev_t *dev);

int spi_flash_enter_quad_mode(flash_dev_t *dev);
int spi_flash_reset_quad_mode(flash_dev_t *dev);

int spi_flash_read(flash_dev_t *dev, u32 addr, u8 *buf, u32 len);
int spi_flash_read_cmd(flash_dev_t *dev, u32 addr, u8 *buf, u32 len, u8 cmd);

int spi_flash_write(flash_dev_t *dev, u32 addr, const u8 *buf, u32 len);
int spi_flash_write_cmd(flash_dev_t *dev, u32 addr, const u8 *buf, u32 len, u8 cmd);

int spi_flash_erase(flash_dev_t *dev, u32 addr);
int spi_flash_erase_cmd(flash_dev_t *dev, u32 addr, u8 cmd);

#ifdef __cplusplus
}
#endif

#endif /* SPI_FLASH_H */
