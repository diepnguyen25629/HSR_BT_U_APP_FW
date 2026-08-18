/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-05-17     armink       the first version
 */

#ifndef _FAL_CFG_H_
#define _FAL_CFG_H_

#define MT25QL128_DEV_NAME "mt25ql128"
#define MT25QL256_DEV_NAME "mt25ql256"

/* ===================== Flash device Configuration ========================= */
extern struct fal_flash_dev mt25ql128_dev;
extern struct fal_flash_dev mt25ql256_dev;

/* flash device table */
/*
#define FAL_FLASH_DEV_TABLE                                                                        \
	{                                                                                          \
		&mt25ql128_dev,                                                                    \
		&mt25ql256_dev,                                                                    \
	}
*/

#define FAL_FLASH_DEV_TABLE                                                                        \
	{                                                                                          \
		&mt25ql256_dev,                                                                    \
	}

/* ====================== Partition Configuration ========================== */

/* Partition table:
 * name             | flash device      | offset     | length
 * "parameter_cfg"    mt25ql128          0      		1MB
 * "bootloader"   	  mt25ql256          0       		3MB
 * "ota1_app"         mt25ql256          0x300000U      14MB
 * "ota2_app"         mt25ql256          0x1100000U     14MB
 * "ota_value"        mt25ql256          0x1F10000U     8KB
 */

#define FAL_PART_HAS_TABLE_CFG
#ifdef FAL_PART_HAS_TABLE_CFG
/* partition table */
/*
#define FAL_PART_TABLE                                                                             \
	{                                                                                          \
		{FAL_PART_MAGIC_WORD, "parameter_cfg", MT25QL128_DEV_NAME, 0, 1024 * 1024, 0},     \
		{FAL_PART_MAGIC_WORD, "bootloader", MT25QL256_DEV_NAME, 0, 3 * 1024 * 1024, 0}, \
		{FAL_PART_MAGIC_WORD, "ota1_app", MT25QL256_DEV_NAME, 0x300000U, 14 * 1024 * 1024,
0},     \
		{FAL_PART_MAGIC_WORD, "ota2_app", MT25QL256_DEV_NAME, 0x1100000U, 14 * 1024 * 1024,
0},     \
		{FAL_PART_MAGIC_WORD, "ota_value", MT25QL256_DEV_NAME, 0x1F10000U, 512 * 1024, 0}, \
	}
*/
#define FAL_PART_TABLE                                                                             \
	{                                                                                          \
		{FAL_PART_MAGIC_WORD, "bootloader", MT25QL256_DEV_NAME, 0, 3 * 1024 * 1024, 0},    \
		{FAL_PART_MAGIC_WORD, "ota0_app", MT25QL256_DEV_NAME, 0x300000U, 14 * 1024 * 1024, \
		 0},                                                                               \
		{FAL_PART_MAGIC_WORD, "ota1_app", MT25QL256_DEV_NAME, 0x1100000U,                  \
		 14 * 1024 * 1024, 0},                                                             \
		{FAL_PART_MAGIC_WORD, "ota_value", MT25QL256_DEV_NAME, 0x1F10000U, 512 * 1024, 0}, \
	}

#endif /* FAL_PART_HAS_TABLE_CFG */

#endif /* _FAL_CFG_H_ */
