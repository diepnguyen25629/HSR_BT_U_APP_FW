/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-01-26     armink       the first version
 */

#include <fal/fal.h>
#include "spi_flash.h"
#include "xspi.h"

flash_dev_t spi_flash_mt25ql256;

static int mt25ql256_init(void)
{
	return spi_flash_init(&spi_flash_mt25ql256, SPI_DEVICE_ID, SPI_SELECT, SPI_INTR_ID,
			      SPI_FLASH_ADDR_4BYTE);
}

static int mt25ql256_read(long offset, uint8_t *buf, size_t size)
{
	int ret;
	ret = spi_flash_read(&spi_flash_mt25ql256, (u32)offset, buf, (u32)size);
	return ret == 0 ? (int)size : -1;
}

static int mt25ql256_write(long offset, const uint8_t *buf, size_t size)
{
	int ret;
	ret = spi_flash_write(&spi_flash_mt25ql256, (u32)offset, buf, (u32)size);
	return ret == 0 ? (int)size : -1;
}

static int mt25ql256_erase(long offset, size_t size)
{
	u32 addr = (u32)offset;
	u32 end = addr + (u32)size;
	int ret;
	while (addr < end) {
		ret = spi_flash_erase(&spi_flash_mt25ql256, addr);
		if (ret != 0) {
			return -1;
		}
		addr += mt25ql256_dev.blk_size;
	}
	return (int)size;
}

struct fal_flash_dev mt25ql256_dev = {
	.name = MT25QL256_DEV_NAME,
	.addr = 0,
	.len = 32 * 1024 * 1024,
	.blk_size = 4 * 1024,
	.ops = {mt25ql256_init, mt25ql256_read, mt25ql256_write, mt25ql256_erase},
	.write_gran = 1};
