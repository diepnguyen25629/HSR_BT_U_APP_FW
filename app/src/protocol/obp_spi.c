#include "protocol/obp_handlers.h"
#include "external_peripherals/spi.h"

int handle_spi_external(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size)
{
	u8 *resp_payload = resp_buf + sizeof(struct obp_header);

	switch (hdr->message_type) {
	case OBP_MSG_GET_NUM_SPI_BUSES: {
		u8 num = spi_get_num_bus();

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_GET_NUM_SPI_CS_SELECTED_BUS: {
		u8 num = spi_get_num_slave();

		return obp_ack_immediate(hdr, &num, 1, resp_buf, resp_size);
	}
	case OBP_MSG_SPI_FULL_DUPLEX_TRANSFER: {
		struct obp_header *resp_hdr = (struct obp_header *)resp_buf;
		int ret;
		u8 spi_bus, spi_slave, spi_numbyte;

		/* In case there is no data in byte remain and imediate data len = 0, return payload
		 * invalid */
		if (!req_payload_len) {
			if (!hdr->immediate_data_len) {
				ret = -1;
			} else {
				spi_bus = hdr->immediate_data[0];
				spi_slave = hdr->immediate_data[1];
				spi_numbyte = hdr->immediate_data[2];

				ret = spi_transfer(spi_bus, spi_slave, &hdr->immediate_data[2],
						   resp_hdr->immediate_data, spi_numbyte);
			}
		} else {
			spi_bus = *(req_payload);
			spi_slave = *(req_payload + 1);
			spi_numbyte = req_payload_len - 2;
			ret = spi_transfer(spi_bus, spi_slave, req_payload + 2, resp_payload,
					   spi_numbyte);
		}

		/* If error, response payload invalid, else return number transmit data */
		if (ret == 0) {
			return obp_ack_payload(hdr, resp_payload, spi_numbyte, resp_buf,
						resp_size);
		}
		return obp_nack(hdr, OBP_ERRNO_INVALID_PAYLOAD, resp_buf, resp_size);
	}

	case OBP_MSG_SET_SPI_CLOCK_LIMIT: {
		return obp_ack_w(hdr, resp_buf, resp_size);
	}
	default: {
		return -1;
	}
	}
}
