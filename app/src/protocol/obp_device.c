#include <string.h>
#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "flash_app.h"
#include "ota.h"
#include "uart/uart.h"
#include "fpga_register/fpga_reg_cfg.h"

static u32 rs232_baudrate = UART_BAUD;

static const char *USER_STRING_IDS[] = {
	ID_USER_STRING_SLOT1,
	ID_USER_STRING_SLOT2,
	ID_USER_STRING_SLOT3,
	ID_USER_STRING_SLOT4,
};

int handle_device(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		   size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;
	u8 *resp_payload = resp_buf + sizeof(struct obp_header);

	switch (hdr->message_type) {
	case OBP_MSG_RESET_DEVICE: {
		reset_fpga();
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_RESET_DEVICE_DEFAULTS: {
		reset_fpga();
		return obp_ack(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_GET_HW_REVISION: {
		u8 rev = PROTOCOL_HARDWARE_VERSION;

		return obp_ack_immediate(hdr, &rev, 1, resp_buf, resp_size);
	}

	case OBP_MSG_GET_FW_REVISION: {
		u8 rev[2] = {(PROTOCOL_FIRMWARE_VERSION >> 0) & 0xFF,
			     (PROTOCOL_FIRMWARE_VERSION >> 8) & 0xFF};

		return obp_ack_immediate(hdr, rev, 2, resp_buf, resp_size);
	}

	case OBP_MSG_GET_FPGA_FW_REVISION: {
		u32 fpga_fw_rev = fpga_reg_read(FPGA_VERSION);
		convert_uint32_to_4byte(fpga_fw_rev, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 2, resp_buf, resp_size);
	}

	case OBP_MSG_GET_SERIAL_NUMBER: {
		if (flash_get(ID_SERIAL_NUMBER, resp_hdr->immediate_data,
			      PROTOCOL_SERIAL_NUMBER_LEN) <= 0) {
			return obp_nack(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, PROTOCOL_SERIAL_NUMBER_LEN, resp_buf,
					  resp_size);
	}

	case OBP_MSG_GET_SERIAL_NUMBER_MAX_LEN: {
		u8 len = PROTOCOL_SERIAL_NUMBER_LEN;

		return obp_ack_immediate(hdr, &len, 1, resp_buf, resp_size);
	}

	case OBP_MSG_SET_SERIAL_NUMBER: {
		if (req_payload_len) {
			flash_set(ID_SERIAL_NUMBER, req_payload, PROTOCOL_SERIAL_NUMBER_LEN);
		} else {
			if (hdr->immediate_data_len) {
				flash_set(ID_SERIAL_NUMBER, hdr->immediate_data,
					  PROTOCOL_SERIAL_NUMBER_LEN);
			}
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_GET_DEVICE_ALIAS: {

		if (flash_get(ID_DEVICE_ALIAS, resp_hdr->immediate_data, PROTOCOL_DEVICE_ALIAS_LEN) <=
		    0) {
			return obp_nack(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, PROTOCOL_DEVICE_ALIAS_LEN, resp_buf,
					  resp_size);
	}
	case OBP_MSG_GET_DEVICE_ALIAS_MAX_LEN: {
		u8 len = PROTOCOL_DEVICE_ALIAS_LEN;

		return obp_ack_immediate(hdr, &len, 1, resp_buf, resp_size);
	}
	case OBP_MSG_SET_DEVICE_ALIAS: {

		if (req_payload_len) {
			flash_set(ID_DEVICE_ALIAS, req_payload, PROTOCOL_DEVICE_ALIAS_LEN);
		} else {
			if (hdr->immediate_data_len) {
				flash_set(ID_DEVICE_ALIAS, hdr->immediate_data,
					  PROTOCOL_DEVICE_ALIAS_LEN);
			}
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_GET_ORIGINAL_DEV_STRING: {
		char original[9] = "hsr_bt_u";
		uint32_t original_len = strlen(original);

		return obp_ack_immediate(hdr, original, original_len, resp_buf, resp_size);
	}
		/**************** USER STORAGE MESSAGES ***************/
		/******************************************************/
	case OBP_MSG_GET_NUM_USER_STRINGS: {
		u8 num = PROTOCOL_NUMBER_OF_AVAILABLE_STRING;

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_USER_STRING_MAX_LEN: {
		u8 len[2] = {(PROTOCOL_MAX_STRING_LEN >> 0) & 0xFF,
			     (PROTOCOL_MAX_STRING_LEN >> 8) & 0xFF};

		return obp_ack_immediate(hdr, len, 2, resp_buf, resp_size);
	}
	case OBP_MSG_GET_USER_STRING: {
		u8 idx = hdr->immediate_data[0];

		if (idx >= PROTOCOL_NUMBER_OF_AVAILABLE_STRING) {
			return obp_nack_w(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
		}
		{
			u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

			flash_get(USER_STRING_IDS[idx], buf, PROTOCOL_MAX_STRING_LEN);
			memcpy(resp_payload, buf, PROTOCOL_MAX_STRING_LEN);
			return obp_ack_payload(hdr, resp_payload, PROTOCOL_MAX_STRING_LEN, resp_buf,
						resp_size);
		}
	}
	/* Set user string */
	case OBP_MSG_SET_USER_STRING: {
		u8 idx;
		const u8 *data;
		u32 data_len;

		if (!req_payload_len) {
			idx = hdr->immediate_data[0];
			data = &hdr->immediate_data[1];
			data_len = hdr->immediate_data_len - 1;
		} else {
			idx = req_payload[0] & 0xFF;
			data = req_payload + 1;
			data_len = req_payload_len - 1;
		}

		if (idx >= PROTOCOL_NUMBER_OF_AVAILABLE_STRING) {
			return obp_nack_w(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
		}
		{
			u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

			memcpy(buf, data, MIN(data_len, PROTOCOL_MAX_STRING_LEN));
			flash_set(USER_STRING_IDS[idx], buf, PROTOCOL_MAX_STRING_LEN);
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/************** RS232 Configuration Messages ************/
		/********************************************************/
	case OBP_MSG_GET_RS232_BAUD: {
		if (flash_get(ID_RS232_BAUDRATE, resp_hdr->immediate_data, sizeof(uint32_t)) <= 0) {
			return obp_nack(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_RS232_FLOW_CONTROL_MODE: {
		u8 zero = 0;

		return obp_ack_immediate(hdr, &zero, 1, resp_buf, resp_size);
	}
	case OBP_MSG_SET_RS232_BAUD: {
		if (hdr->immediate_data_len) {
			rs232_baudrate = convert_array_to_uint32(hdr->immediate_data);
			uart_set_baudrate(rs232_baudrate);
			uart_set_recv_timeout(UART_TIMEOUT(rs232_baudrate));
			return obp_ack_w(hdr, resp_buf, resp_size);
		}
		return obp_nack_w(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
	}
	case OBP_MSG_SET_RS232_FLOW_CONTROL_MODE: {
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SAVE_RS232_SETTING: {
		flash_set(ID_RS232_BAUDRATE, &rs232_baudrate, sizeof(uint32_t));
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/******************* STATUS LED MESSAGE ****************/
		/*******************************************************/
	case OBP_MSG_SET_USER_LED_PATTERN: {
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
