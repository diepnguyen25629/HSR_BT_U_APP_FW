#ifndef SPI_H
#define SPI_H

#include "xspi.h"
#include "xintc.h"
#include "xparameters.h"

#ifndef SPI_NUM_BUS
#define SPI_NUM_BUS 1
#endif

#ifndef SPI_NUM_SLAVE
#define SPI_NUM_SLAVE 1
#endif

struct spi_dev {
	XSpi xspi;
	volatile int tx_rx_complete;
	volatile int transfer_error;
};

extern struct spi_dev spi_dev[SPI_NUM_BUS];

void spi_init(void);

int spi_transfer(u8 bus_id, u8 slave_id, u8 *p_tx, u8 *p_rx, unsigned int size);

u8 spi_get_num_bus(void);
u8 spi_get_num_slave(void);

#endif /* SPI_H */
