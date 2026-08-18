#include <string.h>
#include "protocol/obp_handlers.h"
#include "flash_app.h"

static const char *WAVELENGTH_COEFF_IDS[] = {
	ID_WAVELENGTH_COEFF1,
	ID_WAVELENGTH_COEFF2,
	ID_WAVELENGTH_COEFF3,
	ID_WAVELENGTH_COEFF4,
};

static const char *NONLINEAR_COEFF_IDS[] = {
	ID_NONLINEAR_COEFF1, ID_NONLINEAR_COEFF2, ID_NONLINEAR_COEFF3, ID_NONLINEAR_COEFF4,
	ID_NONLINEAR_COEFF5, ID_NONLINEAR_COEFF6, ID_NONLINEAR_COEFF7, ID_NONLINEAR_COEFF8,
};

static const char *STRAYLIGHT_COEFF_IDS[] = {
	ID_STRAYLIGHT_COEFF1,
	ID_STRAYLIGHT_COEFF2,
};

int handle_calibration(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			u8 *resp_buf, size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;
	u8 *resp_payload = resp_buf + sizeof(struct obp_header);

	switch (hdr->message_type) {
		/*********** WAVELENGTH CALIBRATION MESSAGE *************/
		/********************************************************/
	case OBP_MSG_GET_WL_COEFF_COUNT: {
		u8 num = PROTOCOL_NUM_WAVELENGTH_COEFF;

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_WL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_WAVELENGTH_COEFF) {
			flash_get(WAVELENGTH_COEFF_IDS[idx], resp_hdr->immediate_data, 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_WL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_WAVELENGTH_COEFF) {
			flash_set(WAVELENGTH_COEFF_IDS[idx], &hdr->immediate_data[1], 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	/********* nonlinearity correction calibration messages **/
	/*********************************************************/
	case OBP_MSG_GET_NL_COEFF_COUNT: {
		u8 num = PROTOCOL_NUM_NON_LINEAR_COEFF;

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_NL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_NON_LINEAR_COEFF) {
			flash_get(NONLINEAR_COEFF_IDS[idx], resp_hdr->immediate_data, 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_NL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_NON_LINEAR_COEFF) {
			flash_set(NONLINEAR_COEFF_IDS[idx], &hdr->immediate_data[1], 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	/************** irradiance calbration messages *************/
	/***********************************************************/
	case OBP_MSG_GET_IRRADIANCE_FACTORS: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_NUM_CALIB_FACTORS: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_IRRADIANCE_COLLECTION_AREA: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SET_IRRADIANCE_FACTORS_ALL_PIXELS: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SET_IRRADIANCE_COLLECTION_AREA: {
		return obp_ack(hdr, resp_buf, resp_size);
	}
	/***************** stray light coefficients *************/
	/********************************************************/
	case OBP_MSG_GET_SL_COEFF_COUNT: {
		u8 num = PROTOCOL_NUM_STRAYLIGHT_COEFF;

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_SL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_STRAYLIGHT_COEFF) {
			flash_get(STRAYLIGHT_COEFF_IDS[idx], resp_hdr->immediate_data, 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_SL_COEFF: {
		uint8_t idx = hdr->immediate_data[0];

		if (idx <= PROTOCOL_NUM_STRAYLIGHT_COEFF) {
			flash_set(STRAYLIGHT_COEFF_IDS[idx], &hdr->immediate_data[1], 4);
		} else {
			return obp_nack_w(hdr, OBP_ERRNO_VALUE_NOT_FOUND, resp_buf, resp_size);
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	/******************* bench information messages **********/
	/*********************************************************/
	case OBP_MSG_GET_SLIT_WIDTH: {
		flash_get(ID_SLIT_WIDTH, resp_hdr->immediate_data, 2);
		return obp_ack_immediate(hdr, NULL, 2, resp_buf, resp_size);
	}
	case OBP_MSG_SET_SLIT_WIDTH: {
		flash_set(ID_SLIT_WIDTH, hdr->immediate_data, 2);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_BENCH_GRATING_DESCRIP: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		flash_get(ID_BENCH_GRATING_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		memcpy(resp_payload, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_payload(hdr, resp_payload, PROTOCOL_MAX_STRING_LEN, resp_buf,
					resp_size);
	}
	case OBP_MSG_SET_BENCH_GRATING_DESCRIP: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		if (!req_payload_len) {
			memcpy(buf, hdr->immediate_data,
			       MIN(hdr->immediate_data_len, PROTOCOL_MAX_STRING_LEN));
		} else {
			memcpy(buf, req_payload, MIN(req_payload_len, PROTOCOL_MAX_STRING_LEN));
		}
		flash_set(ID_BENCH_GRATING_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_BENCH_FILTER_DESCRIP: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		flash_get(ID_BENCH_FILTER_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		memcpy(resp_payload, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_payload(hdr, resp_payload, PROTOCOL_MAX_STRING_LEN, resp_buf,
					resp_size);
	}
	case OBP_MSG_SET_BENCH_FILTER_DESCRIP: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		if (!req_payload_len) {
			memcpy(buf, hdr->immediate_data,
			       MIN(hdr->immediate_data_len, PROTOCOL_MAX_STRING_LEN));
		} else {
			memcpy(buf, req_payload, MIN(req_payload_len, PROTOCOL_MAX_STRING_LEN));
		}
		flash_set(ID_BENCH_FILTER_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_BENCH_COATING_DESC: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		flash_get(ID_BENCH_COATING_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		memcpy(resp_payload, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_payload(hdr, resp_payload, PROTOCOL_MAX_STRING_LEN, resp_buf,
					resp_size);
	}
	case OBP_MSG_SET_BENCH_COATING_DESC: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		if (!req_payload_len) {
			memcpy(buf, hdr->immediate_data,
			       MIN(hdr->immediate_data_len, PROTOCOL_MAX_STRING_LEN));
		} else {
			memcpy(buf, req_payload, MIN(req_payload_len, PROTOCOL_MAX_STRING_LEN));
		}
		flash_set(ID_BENCH_COATING_DESC, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_DETECTOR_SERIAL_NUM: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		flash_get(ID_DETECTOR_SERIAL_NUMBER, buf, PROTOCOL_MAX_STRING_LEN);
		memcpy(resp_payload, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_payload(hdr, resp_payload, PROTOCOL_MAX_STRING_LEN, resp_buf,
					resp_size);
	}
	case OBP_MSG_SET_DETECTOR_SERIAL_NUM: {
		u8 buf[PROTOCOL_MAX_STRING_LEN] = {0};

		if (!req_payload_len) {
			memcpy(buf, hdr->immediate_data,
			       MIN(hdr->immediate_data_len, PROTOCOL_MAX_STRING_LEN));
		} else {
			memcpy(buf, req_payload, MIN(req_payload_len, PROTOCOL_MAX_STRING_LEN));
		}
		flash_set(ID_DETECTOR_SERIAL_NUMBER, buf, PROTOCOL_MAX_STRING_LEN);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
