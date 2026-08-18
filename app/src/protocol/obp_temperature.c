#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "temperature/temperature.h"

int handle_temperature(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			u8 *resp_buf, size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;

	switch (hdr->message_type) {
	case OBP_MSG_GET_TEMP_SENSOR_COUNT: {
		u8 count = (PROTOCOL_TEMP_SENSOR_COUNT >> 0) & 0xFF;

		return obp_ack_immediate(hdr, &count, 1, resp_buf, resp_size);
	}
	case OBP_MSG_READ_TEMP_SENSOR: {
		float temp = 0;

		switch (hdr->immediate_data[0]) {
		case 0: {
			temp = temperature_get_celsius();
			break;
		}
		case 1: {
			temp = 0;
			break;
		}
		case 2: {
			temp = tmp112_get_celsius();
			break;
		}
		case 3: {
			temp = 0;
			break;
		}
		default: {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		}
		convert_floating_point_to_4byte(temp, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_READ_ALL_TEMP_SENSORS: {
		float temp = 0;
		temp = temperature_get_celsius();
		convert_floating_point_to_4byte(temp, resp_hdr->immediate_data);
		temp = 0;
		convert_floating_point_to_4byte(temp, resp_hdr->immediate_data + 4);
		temp = tmp112_get_celsius();
		convert_floating_point_to_4byte(temp, resp_hdr->immediate_data + 8);
		temp = 0;
		convert_floating_point_to_4byte(temp, resp_hdr->immediate_data + 12);
		return obp_ack_immediate(hdr, NULL, 16, resp_buf, resp_size);
	}
	case OBP_MSG_GET_TEC_EN: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_TEC_SETPOINT: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_IS_TEC_STABLE: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_TEC_TEMP: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SET_TEC_EN: {
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SET_TEC_SETPOINT: {
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
