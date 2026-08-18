#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "fpga_register/fpga_reg_cfg.h"
#include "spectrometer.h"
#include "sleep.h"

static u8 device_idle_status;

int handle_spectrometer(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;

	switch (hdr->message_type) {
		/************** GENERAL MESSAGE ******************/
	case OBP_MSG_ABORT_ACQUISITION: {
		fpga_reg_write(FPGA_STATUS, DEVICE_IDLE_STATE);
		device_idle_status = 1;
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/**************** BUFFERING MESSAGES ***************/
		/***************************************************/
	case OBP_MSG_GET_MAX_BUFFER_SIZE: {
		convert_uint32_to_4byte(MAX_BUFFER, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_CURRENT_BUFFER_SIZE: {
		u32 size_buf = fpga_reg_read(FPGA_BUFFER_SIZE) / NUMB_RD_SPEC;
		convert_uint32_to_4byte(size_buf, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_CLEAR_BUFFERED_SPECTRA: {
		fpga_reg_write(FPGA_CLR_ALLBUFFER, CLR_ALLBUFFER_ON);
		usleep(1);
		fpga_reg_write(FPGA_CLR_ALLBUFFER, CLR_ALLBUFFER_OFF);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_REMOVE_OLDEST_SPECTRA: {
		u32 number_remove = convert_array_to_uint32(hdr->immediate_data);
		fpga_reg_write(FPGA_RM_SPEC, number_remove);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_SET_CURRENT_BUFFER_SIZE: {
		u32 buffer_size = convert_array_to_uint32(hdr->immediate_data);
		buffer_size = CLAMP(buffer_size, MIN_BUFFER, MAX_BUFFER) * NUMB_RD_SPEC;
		fpga_reg_write(FPGA_BUFFER_SIZE, buffer_size);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/*** SPECTRAL ACQUISITION CONTROL MESSAGES ***/
		/*********************************************/
	case OBP_MSG_GET_BUFFERED_SPECTRA_COUNT: {
		u32 num_spectra = fpga_reg_read(FPGA_NUM_SPEC) / NUMB_RD_SPEC;
		convert_uint32_to_4byte(num_spectra, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_ACQUIRE_SPECTRA: {
		fpga_reg_write(FPGA_STATUS, ACQUIRE_SPECTRA_INTO_BUFF);
		device_idle_status = 0;
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_DEVICE_STATUS: {
		u32 device_status = fpga_reg_read(FPGA_STATUS);

		convert_uint32_to_4byte(device_status, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}

		/************* BUFFERED SPECTRUM RETRIEVAL MESSAGES **********/
		/*************************************************************/
	case OBP_MSG_GET_BUFFERED_SPECTRUM_WITH_META: {
		u32 trigger_mode = NORMAL_MODE;

		/* When abort acquisition, if have no spectrum in buffer, response not ready */
		if ((device_idle_status == 1) && (fpga_reg_read(FPGA_NUM_SPEC) == 0)) {
			return obp_nack(hdr, OBP_ERRNO_DEVICE_BUSY, resp_buf, resp_size);
		}
		/* Check trigger mode, if ondemand mode, clear all buffer and then send a
		 * software trigger mode */
		trigger_mode = fpga_reg_read(FPGA_TRIGGERMODE);
		if (trigger_mode == ON_DEMAND_MODE) {
			fpga_reg_write(FPGA_CLR_ALLBUFFER, CLR_ALLBUFFER_ON);
			usleep(1);
			fpga_reg_write(FPGA_CLR_ALLBUFFER, CLR_ALLBUFFER_OFF);
		}

		/*
		while (!fpga_reg_read(FPGA_ISBUFFEREMPTY)) {
		};
		*/

		spectrometer_acquire_data(resp_buf + sizeof(struct obp_header));
		return obp_ack_payload(hdr, resp_buf + sizeof(struct obp_header),
					PROTOCOL_META_LEN + PIXEL_NUMBER * 4, resp_buf, resp_size);
	}

		/************* INTEGRATION TIME MESSAGE ******************/
		/*********************************************************/

	case OBP_MSG_GET_INTEGRATION_TIME: {
		u32 integ_time = fpga_reg_read(FPGA_INTEGTIME);

		convert_uint32_to_4byte(integ_time, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_MIN_INTEGRATION_TIME: {
		convert_uint32_to_4byte(INTEGRATION_TIME_MINIMUM, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_MAX_INTEGRATION_TIME: {
		convert_uint32_to_4byte(INTEGRATION_TIME_MAXIMUM, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_INTEGRATION_TIME_STEP: {
		convert_uint32_to_4byte(INTEGRATION_TIME_INCREMENT, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_INTEGRATION_TIME: {
		u32 integ_time = convert_array_to_uint32(hdr->immediate_data);

		integ_time = CLAMP(integ_time, INTEGRATION_TIME_MINIMUM, INTEGRATION_TIME_MAXIMUM);
		fpga_reg_write(FPGA_INTEGTIME, integ_time);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/***************** TRIGGERING MESSAGES ***************/
		/*****************************************************/

	case OBP_MSG_GET_TRIGGER_MODE: {
		u32 trigger_mode = fpga_reg_read(FPGA_TRIGGERMODE);

		convert_uint32_to_4byte(trigger_mode, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
	case OBP_MSG_SET_TRIGGER_MODE: {
		u8 trigger_mode[4] = {NORMAL_MODE, EX_HARDWARE_LEVEL_TRIGGER_MODE,
				      EX_SYNC_TRIGGER_MODE, EX_EDGE_TRIGGER_MODE};
		u8 idx = hdr->immediate_data[0];

		if (idx < sizeof(trigger_mode)) {
			fpga_reg_write(FPGA_TRIGGERMODE, (u32)trigger_mode[idx]);
			return obp_ack_w(hdr, resp_buf, resp_size);
		}
		return obp_nack_w(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
	}

		/*************** other acquisition parameter messages ********/
		/*************************************************************/
	case OBP_MSG_GET_LAMP_ENABLE: {
		u32 lamp_enable = fpga_reg_read(FPGA_LAMPENABLE);

		convert_uint32_to_4byte(lamp_enable, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
	case OBP_MSG_SET_LAMP_ENABLE: {
		fpga_reg_write(FPGA_LAMPENABLE, hdr->immediate_data[0]);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_ACQ_DELAY: {
		u32 acq_delay = fpga_reg_read(FPGA_ACQUIDELAY);

		convert_uint32_to_4byte(acq_delay, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_MIN_ACQ_DELAY: {
		convert_uint32_to_4byte(ACQUISITION_DELAY_MINIMUM, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_MAX_ACQ_DELAY: {
		convert_uint32_to_4byte(ACQUISITION_DELAY_MAXIMUM, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_ACQ_DELAY_STEP: {
		convert_uint32_to_4byte(ACQUISITION_DELAY_INCREMENT, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_ACQ_DELAY: {
		u32 val = convert_array_to_uint32(hdr->immediate_data);

		val = CLAMP(val, ACQUISITION_DELAY_MINIMUM, ACQUISITION_DELAY_MAXIMUM);
		fpga_reg_write(FPGA_ACQUIDELAY, val);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_GET_NUMBER_OF_PIXELS: {
		resp_hdr->immediate_data[0] = PIXEL_NUMBER & 0xFF;
		resp_hdr->immediate_data[1] = (PIXEL_NUMBER >> 8) & 0xFF;
		return obp_ack_immediate(hdr, NULL, 2, resp_buf, resp_size);
	}
		/********************* OFFSET LEVEL *********************/
		/********************************************************/
	case OBP_MSG_SET_DAC_OFFSET: {
		u32 dac_offset = convert_array_to_uint32(hdr->immediate_data);

		fpga_reg_write(FPGA_OFFSET_LEVEL, dac_offset);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_DAC_OFFSET: {
		u32 offset_level = fpga_reg_read(FPGA_OFFSET_LEVEL);

		convert_uint32_to_4byte(offset_level, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
		/******************* SATURATION LEVEL *******************/
		/********************************************************/
	case OBP_MSG_SET_SATURATION_LEVEL: {
		u32 saturation_level = convert_array_to_uint32(hdr->immediate_data);

		fpga_reg_write(FPGA_SATURATION_LEVEL, saturation_level);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_SATURATION_LEVEL: {
		u32 saturation_level = fpga_reg_read(FPGA_SATURATION_LEVEL);

		convert_uint32_to_4byte(saturation_level, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
