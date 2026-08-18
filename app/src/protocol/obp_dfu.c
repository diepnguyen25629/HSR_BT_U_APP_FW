#include <string.h>
#include "protocol/obp_handlers.h"
#include "ota.h"
#include "spi_flash/spi_flash.h"
#include "fal/fal.h"
#include "sleep.h"

#define UPDATE_FIRM_BUF_SIZE (FLASH_PAGE_SIZE * 4 * 4)

#define ENABLE_FLASH_VERIFY 0

static struct {
	u8 buf[UPDATE_FIRM_BUF_SIZE];
	u32 len_write;
	u32 offset_write;
} firmware_update;

#if ENABLE_FLASH_VERIFY
static u8 fw_verify_buf[UPDATE_FIRM_BUF_SIZE];
#endif

static const struct fal_partition *fw_part;

static int handle_fpga_dfu(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			    u8 *resp_buf, size_t *resp_size)
{
	u8 update_success = 1;
	u8 update_fail = 0;
	u8 ota_value = 0;

	switch (hdr->immediate_data_len) {
	case 0: {
		if (firmware_update.len_write + req_payload_len > UPDATE_FIRM_BUF_SIZE) {
			return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
		}

		memcpy(firmware_update.buf + firmware_update.len_write, req_payload, req_payload_len);
		firmware_update.len_write += req_payload_len;
		break;
	}

	case 1: {
		if (hdr->immediate_data[0] == 0xCC &&
		    firmware_update.len_write >= UPDATE_FIRM_BUF_SIZE) {
			int ret;

			ret = fal_partition_erase(fw_part, firmware_update.offset_write,
						  UPDATE_FIRM_BUF_SIZE);
			if (ret == -1) {
				firmware_update.len_write = 0;
				return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
			}

			ret = fal_partition_write(fw_part, firmware_update.offset_write,
						  firmware_update.buf, UPDATE_FIRM_BUF_SIZE);
			if (ret == -1) {
				firmware_update.len_write = 0;
				return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
			}

#if ENABLE_FLASH_VERIFY
			ret = fal_partition_read(fw_part, firmware_update.offset_write,
						 fw_verify_buf, UPDATE_FIRM_BUF_SIZE);
			if (ret == -1 ||
			    memcmp(fw_verify_buf, firmware_update.buf, UPDATE_FIRM_BUF_SIZE) != 0) {
				firmware_update.len_write = 0;
				return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
			}
#endif

			firmware_update.offset_write += firmware_update.len_write;
			firmware_update.len_write = 0;
		}
		break;
	}

	case 2: {
		ota_get_value(&ota_value);

		if (hdr->immediate_data[0] == 0xAA && hdr->immediate_data[1] == 0xAA) {
			if (ota_value == OTA0_APP) {
				fw_part = fal_partition_find("ota1_app");
			} else if (ota_value == OTA1_APP) {
				fw_part = fal_partition_find("ota0_app");
			}

			if (!fw_part) {
				return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
			}

			firmware_update.len_write = 0;
			firmware_update.offset_write = 0;
		} else if (hdr->immediate_data[0] == 0xBB && hdr->immediate_data[1] == 0xBB) {
			if (firmware_update.len_write > 0) {
				int ret;

				memset(&firmware_update.buf[firmware_update.len_write], 0xFF,
				       UPDATE_FIRM_BUF_SIZE - firmware_update.len_write);

				ret = fal_partition_erase(fw_part, firmware_update.offset_write,
							  UPDATE_FIRM_BUF_SIZE);
				if (ret == -1) {
					firmware_update.len_write = 0;
					return obp_ack_immediate(hdr, &update_fail, 1, resp_buf,
								  resp_size);
				}

				ret = fal_partition_write(fw_part, firmware_update.offset_write,
							  firmware_update.buf,
							  UPDATE_FIRM_BUF_SIZE);
				if (ret == -1) {
					firmware_update.len_write = 0;
					return obp_ack_immediate(hdr, &update_fail, 1, resp_buf,
								  resp_size);
				}

#if ENABLE_FLASH_VERIFY
				ret = fal_partition_read(fw_part, firmware_update.offset_write,
							 fw_verify_buf, UPDATE_FIRM_BUF_SIZE);
				if (ret == -1 || memcmp(fw_verify_buf, firmware_update.buf,
							UPDATE_FIRM_BUF_SIZE) != 0) {
					firmware_update.len_write = 0;
					return obp_ack_immediate(hdr, &update_fail, 1, resp_buf,
								  resp_size);
				}
#endif
			}
			firmware_update.len_write = 0;

			if (ota_value == OTA0_APP) {
				ota_update_value(OTA1_APP);
			} else if (ota_value == OTA1_APP) {
				ota_update_value(OTA0_APP);
			}
			{
				int rc;
				rc = obp_ack_immediate(hdr, &update_success, 1, resp_buf,
							resp_size);

				usleep(100000);
				reset_fpga();
				return rc;
			}
		}
		break;
	}

	case 16: {
		if (firmware_update.len_write + hdr->immediate_data_len > UPDATE_FIRM_BUF_SIZE) {
			return obp_ack_immediate(hdr, &update_fail, 1, resp_buf, resp_size);
		}

		memcpy(firmware_update.buf + firmware_update.len_write, hdr->immediate_data,
		       hdr->immediate_data_len);
		firmware_update.len_write += hdr->immediate_data_len;
		break;
	}

	default: {
		break;
	}
	}

	return obp_ack_immediate(hdr, &update_success, 1, resp_buf, resp_size);
}

int handle_dfu(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		size_t *resp_size)
{
	switch (hdr->message_type) {
	case OBP_MSG_FPGA_DFU_MODE_CMD: {
		return handle_fpga_dfu(hdr, req_payload, req_payload_len, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
