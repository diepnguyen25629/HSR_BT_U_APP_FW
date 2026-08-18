#include "xil_printf.h"
#include "ota.h"
#include "spi_flash/spi_flash.h"
#include "hwicap/hwicap.h"
#include "fal/fal.h"
#include "flash_app.h"

void ota_init(void)
{
	/* TO DO */
}

int ota_update_value(enum ota_app ota_val)
{
	u8 val = (u8)ota_val;
	return flash_set(ID_OTA_VALUE, &val, sizeof(val));
}

int ota_get_value(u8 *ota_val)
{
	int size = flash_get(ID_OTA_VALUE, ota_val, sizeof(*ota_val));
	return (size == (int)sizeof(*ota_val)) ? 0 : -1;
}

int ota_erase_firmware_update(enum ota_app ota_erase)
{
	const struct fal_partition *fw_part;

	if (ota_erase == OTA0_APP) {
		fw_part = fal_partition_find("ota0_app");
	} else if (ota_erase == OTA1_APP) {
		fw_part = fal_partition_find("ota1_app");
	}

	if (!fw_part) {
		return -1;
	}

	return fal_partition_erase_all(fw_part);
}

int reset_fpga(void)
{
	return hwicap_goto(BOOTLOADER_BOOT_ADDRESS);
}

int ota_jump_app(enum ota_app ota_val)
{
	if (ota_val == OTA0_APP) {
		return hwicap_goto(BOOTLOADER_OTA0_ADDRESS);
	} else if (ota_val == OTA1_APP) {
		return hwicap_goto(BOOTLOADER_OTA1_ADDRESS);
	}

	if (ota_update_value(OTA0_APP) != 0) {
		return -1;
	}
	return hwicap_goto(BOOTLOADER_OTA0_ADDRESS);
}
