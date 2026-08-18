#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "fpga_register/fpga_reg_cfg.h"

static u8 u8_change_cont_strobe_witdh;

int handle_strobe(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		   size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;

	switch (hdr->message_type) {
		/* GET SINGLE STROBE PULSE DELAY */
	case OBP_MSG_GET_SS_PULSE_DELAY: {
		u32 pulse_delay = fpga_reg_read(FPGA_SSHIGHDELAY);

		convert_uint32_to_4byte(pulse_delay, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* GET SINGLE STROBE PULSE WIDTH */
	case OBP_MSG_GET_SS_PULSE_WIDTH: {
		u32 strobe_width = get_single_strobe_width();

		convert_uint32_to_4byte(strobe_width, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* GET SINGLE STROBE ENABLE */
	case OBP_MSG_GET_SS_ENABLE: {
		u32 ss_enable = fpga_reg_read(FPGA_SINGLE_STROBE_EN);

		convert_uint32_to_4byte(ss_enable, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
		/* GET SINGLE STROBE PULSE DELAY: MINUMIM */
	case OBP_MSG_GET_SS_MIN_PULSE_DELAY: {
		convert_uint32_to_4byte(SINGLE_STROBE_DELAY_MIN, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* GET SINGLE STROBE PULSE DELAY: MAXIMUM */
	case OBP_MSG_GET_SS_MAX_PULSE_DELAY: {
		convert_uint32_to_4byte(SINGLE_STROBE_DELAY_MAX, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* GET SINGLE STROBE PULSE DELAY: INCREMENT */
	case OBP_MSG_GET_SS_PULSE_DELAY_STEP: {
		convert_uint32_to_4byte(SINGLE_STROBE_DELAY_INCRE, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* SET SINGLE STROBE PULSE DELAY */
	case OBP_MSG_SET_SS_PULSE_DELAY: {
		u32 pulse_delay = convert_array_to_uint32(hdr->immediate_data);

		pulse_delay = CLAMP(pulse_delay, SINGLE_STROBE_DELAY_MIN, SINGLE_STROBE_DELAY_MAX);
		set_single_strobe_pulse_delay(pulse_delay);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/* SET SINGLE STROBE PULSE WIDTH */
	case OBP_MSG_SET_SS_PULSE_WIDTH: {
		u32 pulse_width = convert_array_to_uint32(hdr->immediate_data);
		set_single_strobe_width(pulse_width);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/* SET SINGLE STROBE ENABLE */
	case OBP_MSG_SET_SS_ENABLE: {
		fpga_reg_write(FPGA_SINGLE_STROBE_EN, (u32)hdr->immediate_data[0]);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

		/********************** CONTINUOS STROBE MESSAGES ********/
		/*********************************************************/

	case OBP_MSG_GET_CS_ENABLE: {
		u32 cs_enable = fpga_reg_read(FPGA_CON_STROBE_EN);

		convert_uint32_to_4byte(cs_enable, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_CS_MIN_PERIOD: {
		convert_uint32_to_4byte(COUTINUOUS_STROBE_PERIOD_MIN, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_CS_MAX_PERIOD: {
		convert_uint32_to_4byte(COUTINUOUS_STROBE_PERIOD_MAX, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_GET_CS_STEP_SIZE: {
		convert_uint32_to_4byte(COUTINUOUS_STROBE_PERIOD_INCRE, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* Get continuous strobe width */
	case OBP_MSG_GET_CS_WIDTH: {
		u32 cont_width = fpga_reg_read(FPGA_CONTWIDTH);

		convert_uint32_to_4byte(cont_width, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* Set continuous strobe width */
	case OBP_MSG_SET_CS_WIDTH: {
		u32 cont_width = convert_array_to_uint32(hdr->immediate_data);
		fpga_reg_write(FPGA_CONTWIDTH, cont_width);
		u8_change_cont_strobe_witdh = 0x01;
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
		/* Get continuous strobe period */
	case OBP_MSG_GET_CS_PERIOD: {
		u32 cont_period = fpga_reg_read(FPGA_CONTPERIOD);

		convert_uint32_to_4byte(cont_period, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
		/* Set continuous strobe period */
	case OBP_MSG_SET_CS_PERIOD: {
		u32 val = convert_array_to_uint32(hdr->immediate_data);

		/* Check exception */
		val = CLAMP(val, COUTINUOUS_STROBE_PERIOD_MIN, COUTINUOUS_STROBE_PERIOD_MAX);
		fpga_reg_write(FPGA_CONTPERIOD, val);
		/* Default continuous strobe width is 50% duty cycle, only change when set */
		if (u8_change_cont_strobe_witdh == 0x00) {
			fpga_reg_write(FPGA_CONTWIDTH, val / 2);
		}
		return obp_ack_w(hdr, resp_buf, resp_size);
	}

	case OBP_MSG_SET_CS_ENABLE: {
		fpga_reg_write(FPGA_CON_STROBE_EN, (u32)hdr->immediate_data[0]);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
