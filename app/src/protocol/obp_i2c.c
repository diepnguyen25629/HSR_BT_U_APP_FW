#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "external_peripherals/iic.h"

int handle_i2c_external(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size)
{
	u8 *resp_payload = resp_buf + sizeof(struct obp_header);

	switch (hdr->message_type) {
	case OBP_MSG_GET_NUM_I2C_BUSES: {
		u8 num = iic_get_num_bus();

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_I2C_BUS_READ: {
		int ret;
		u8 iic_addr, iic_numbyte, iic_inst;

		/* In case there is no data in byte remain and imediate data len = 0, return payload
		 * invalid */
		if (!req_payload_len) {
			if (!hdr->immediate_data_len) {
				ret = -1;
			} else {
				iic_inst = hdr->immediate_data[0];
				iic_addr = hdr->immediate_data[1];
				iic_numbyte = hdr->immediate_data[2];

				ret = iic_master_recv(&iic_bus[iic_inst], iic_addr, resp_payload,
						      iic_numbyte);
			}
		} else {
			iic_inst = *(req_payload);
			iic_addr = *(req_payload + 1);
			iic_numbyte = *(req_payload + 2);
			ret = iic_master_recv(&iic_bus[iic_inst], iic_addr, resp_payload,
					      iic_numbyte);
		}

		/* If error, response payload invalid, else return number transmit data */
		if (!ret) {
			return obp_ack_payload(hdr, resp_payload, iic_numbyte, resp_buf,
						resp_size);
		}
		return obp_nack(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
	}
	case OBP_MSG_I2C_BUS_WRITE: {
		int ret;
		u8 iic_addr, iic_numbyte, iic_inst;

		/* In case there is no data in byte remain and imediate data len = 0, return payload
		 * invalid */
		if (!req_payload_len) {
			if (!hdr->immediate_data_len) {
				ret = -1;
			} else {
				iic_inst = hdr->immediate_data[0];
				iic_addr = hdr->immediate_data[1];
				iic_numbyte = hdr->immediate_data_len - 2;

				ret = iic_master_send(&iic_bus[iic_inst], iic_addr,
						      &hdr->immediate_data[2], iic_numbyte);
			}
		} else {
			iic_inst = *(req_payload);
			iic_addr = *(req_payload + 1);
			iic_numbyte = *(req_payload + 2);
			ret = iic_master_send(&iic_bus[iic_inst], iic_addr, req_payload + 2,
					      iic_numbyte);
		}

		/* If error, response payload invalid, else return number transmit data */
		if (!ret) {
			u8 len[2] = {(iic_numbyte >> 0) & 0xFF, (iic_numbyte >> 8) & 0xFF};

			return obp_ack_immediate(hdr, len, 2, resp_buf, resp_size);
		}
		return obp_nack(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
	}
	case OBP_MSG_SET_I2C_CLOCK_LIMIT: {
		u8 iic_inst = hdr->immediate_data[0];
		u32 freq_hz = convert_array_to_uint32(&hdr->immediate_data[1]);

		iic_set_scl_freq(&iic_bus[iic_inst], freq_hz);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
