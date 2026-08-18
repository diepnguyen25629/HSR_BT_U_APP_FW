#include "protocol/obp_handlers.h"
#include "convert_type.h"
#include "external_peripherals/gpio.h"

int handle_gpio(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		 size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;

	switch (hdr->message_type) {
	case OBP_MSG_GET_GPIO_PIN_COUNT: {
		u8 num = gpio_get_num();

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_GPIO_OUTPUT_ENABLE: {
		u32 output_enable = gpio_get_output_enable_vector();

		convert_uint32_to_4byte(output_enable, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_GPIO_OUTPUT_ENABLE: {
		u32 arg1 = convert_array_to_uint32(&hdr->immediate_data[0]);
		u32 arg2 = convert_array_to_uint32(&hdr->immediate_data[4]);

		gpio_set_output_enable_vector(arg1, arg2);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	case OBP_MSG_GET_GPIO_VALUE: {
		u32 gpio_value = gpio_get_value_vector();

		convert_uint32_to_4byte(gpio_value, resp_hdr->immediate_data);
		return obp_ack_immediate(hdr, NULL, 4, resp_buf, resp_size);
	}
	case OBP_MSG_SET_GPIO_VALUE: {
		u32 arg1 = convert_array_to_uint32(&hdr->immediate_data[0]);
		u32 arg2 = convert_array_to_uint32(&hdr->immediate_data[4]);

		gpio_set_value_vector(arg1, arg2);
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
