#ifndef OTA_H_
#define OTA_H_

#define BOOTLOADER_BOOT_ADDRESS     0x00U
#define BOOTLOADER_OTA0_ADDRESS     0x300000U
#define BOOTLOADER_OTA1_ADDRESS     0x1100000U
#define BOOTLOADER_OTA_DATA_ADDRESS 0x1F10000U

enum ota_app {
	OTA0_APP,
	OTA1_APP,
};

void ota_init(void);
int ota_update_value(enum ota_app ota_val);
int ota_get_value(u8 *ota_val);
int ota_erase_firmware_update(enum ota_app ota_erase);
int ota_jump_app(enum ota_app ota_val);
int reset_fpga(void);

#endif /*BOOTLOADER_H_*/
