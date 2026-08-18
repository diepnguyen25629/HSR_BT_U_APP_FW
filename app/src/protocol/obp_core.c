#include "protocol/obp_handlers.h"
#include "uart/uart.h"
#include "usb_fifo/usb_fifo.h"
#include "md5.h"
#include "msgq.h"
#include "xil_printf.h"
#include "measure_time/measure_time.h"

/* Set to 1 to print how long request validation + dispatch + handler +
 * transport send take, per message.
 */
#define PROTOCOL_PROFILE 1

IEVENT_DEFINE_BASE(PROTOCOL_BASE);

static u8 obp_resp_buf[PROTOCOL_TX_MAX_LEN] __attribute__((aligned(16)));

static void obp_transport_send(int id, u8 *resp_buf, size_t resp_size)
{
	switch (id) {
	case PROTOCOL_USB_EVENT: {
		usb_fifo_send(resp_buf, resp_size);
		break;
	}
	case PROTOCOL_UART_EVENT: {
		uart_send(resp_buf, resp_size);
		break;
	}
	default:
		break;
	}
}

void protocol_event_handler(void *arg, const char *base, int id, uint32_t data)
{
	u8 *req_buf;
	u32 req_len = data;
	size_t resp_size = 0;

	if (base != PROTOCOL_BASE) {
		return;
	}
	switch (id) {
	case PROTOCOL_USB_EVENT: {

		req_buf = (u8 *)msgq_peek(&usb_fifo_msgq);
		obp_handler(req_buf, req_len, obp_resp_buf, &resp_size);
#if PROTOCOL_PROFILE
		u32 t_start = measure_time_start();
#endif
		if (resp_size) {
			obp_transport_send(PROTOCOL_USB_EVENT, obp_resp_buf, resp_size);
		}
#if PROTOCOL_PROFILE
		u32 duration_us = measure_time_ticks_to_us(measure_time_start() - t_start);
		xil_printf("[PROTOCOL][USB] msg=0x%06X process+send=%luus\r\n",
			   (unsigned int)((struct obp_header *)req_buf)->message_type,
			   (unsigned long)duration_us);
#endif
		msgq_skip(&usb_fifo_msgq);
		break;
	}
	case PROTOCOL_UART_EVENT: {
#if PROTOCOL_PROFILE
		u32 t_start = measure_time_start();
#endif
		req_buf = (u8 *)msgq_peek(&uart_msgq);
		obp_handler(req_buf, req_len, obp_resp_buf, &resp_size);
		if (resp_size) {
			obp_transport_send(PROTOCOL_UART_EVENT, obp_resp_buf, resp_size);
		}
#if PROTOCOL_PROFILE
		u32 duration_us = measure_time_ticks_to_us(measure_time_start() - t_start);
		xil_printf("[PROTOCOL][UART] msg=0x%06X process+send=%luus\r\n",
			   (unsigned int)((struct obp_header *)req_buf)->message_type,
			   (unsigned long)duration_us);
#endif
		msgq_skip(&uart_msgq);
		break;
	}
	default: {
		break;
	}
	}
}

static int obp_respond(const struct obp_header *req_hdr, u16 flags, u16 err_code,
			const void *immediate, u8 immediate_len, const void *payload,
			u32 payload_len, u8 *resp_buf, size_t *resp_size)
{
	struct obp_header *resp_hdr = (struct obp_header *)resp_buf;
	u8 *checksum;
	u32 resp_len;

	immediate_len = MIN(immediate_len, sizeof(resp_hdr->immediate_data));

	resp_hdr->start_bytes = req_hdr->start_bytes;
	resp_hdr->protocol_version = req_hdr->protocol_version;
	resp_hdr->flags = flags | OBP_FLAG_RESPONSE;
	resp_hdr->errno = err_code;
	resp_hdr->message_type = req_hdr->message_type;
	resp_hdr->regarding = req_hdr->regarding;
	memset(resp_hdr->reserved, 0, sizeof(resp_hdr->reserved));
	resp_hdr->checksum_type = req_hdr->checksum_type;
	resp_hdr->immediate_data_len = immediate_len;
	resp_hdr->bytes_remaining = PROTOCOL_MIN_BYTE_REMAIN + payload_len;

	/* If immediate is NULL, the caller already wrote immediate_len bytes
	 * directly into resp_hdr->immediate_data before calling us (e.g. via
	 * fpga_reg_read()/flash_get() straight into the response buffer) --
	 * don't clobber them.
	 */
	if (immediate && immediate_len) {
		memcpy(resp_hdr->immediate_data, immediate, immediate_len);
	}

	if (payload && payload_len && payload != resp_buf + sizeof(struct obp_header)) {
		memcpy(resp_buf + sizeof(struct obp_header), payload, payload_len);
	}

	resp_len = sizeof(struct obp_header) + payload_len;
	checksum = resp_buf + resp_len;

	switch (resp_hdr->checksum_type) {
	case OBP_CHECKSUM_MD5: {
		calculate_md5(resp_buf, resp_len, checksum);
		break;
	}
	case OBP_CHECKSUM_NONE:
	default: {
		memset(checksum, 0, PROTOCOL_CHECKSUM_LEN);
		break;
	}
	}
	memcpy(checksum + PROTOCOL_CHECKSUM_LEN, (const uint8_t[]){0xC5, 0xC4, 0xC3, 0xC2}, 4);

	*resp_size = resp_len + PROTOCOL_END_LEN;
	return 0;
}

/* read commands: always respond, regardless of ACK_REQUESTED */
int obp_ack(struct obp_header *hdr, u8 *resp_buf, size_t *resp_size)
{
	return obp_respond(hdr, OBP_FLAG_ACK, OBP_ERRNO_SUCCESS, NULL, 0, NULL, 0, resp_buf,
			    resp_size);
}

/* write commands: only if ACK_REQUESTED */
int obp_ack_w(struct obp_header *hdr, u8 *resp_buf, size_t *resp_size)
{
	if (!(hdr->flags & OBP_FLAG_ACK_REQUESTED)) {
		*resp_size = 0;
		return 0;
	}
	return obp_respond(hdr, OBP_FLAG_ACK, OBP_ERRNO_SUCCESS, NULL, 0, NULL, 0, resp_buf,
			    resp_size);
}

/* read commands returning up to 16 bytes of reply data in the header's immediate_data */
int obp_ack_immediate(struct obp_header *hdr, const void *data, u8 len, u8 *resp_buf,
		       size_t *resp_size)
{
	return obp_respond(hdr, OBP_FLAG_ACK, OBP_ERRNO_SUCCESS, data, len, NULL, 0, resp_buf,
			    resp_size);
}

/* read commands returning reply data too large for immediate_data (>16 bytes) */
int obp_ack_payload(struct obp_header *hdr, const void *payload, u32 len, u8 *resp_buf,
		     size_t *resp_size)
{
	return obp_respond(hdr, OBP_FLAG_ACK, OBP_ERRNO_SUCCESS, NULL, 0, payload, len, resp_buf,
			    resp_size);
}

/* read command errors: always respond -- client is blocking on a receive */
int obp_nack(struct obp_header *hdr, u16 err_code, u8 *resp_buf, size_t *resp_size)
{
	return obp_respond(hdr, OBP_FLAG_NACK, err_code, NULL, 0, NULL, 0, resp_buf, resp_size);
}

/* write command errors + validation errors: only if ACK_REQUESTED */
int obp_nack_w(struct obp_header *hdr, u16 err_code, u8 *resp_buf, size_t *resp_size)
{
	if (!(hdr->flags & OBP_FLAG_ACK_REQUESTED)) {
		*resp_size = 0;
		return 0;
	}
	return obp_respond(hdr, OBP_FLAG_NACK, err_code, NULL, 0, NULL, 0, resp_buf, resp_size);
}

static int obp_validate(u8 *req_buf, u32 req_len, struct obp_header **hdr_out,
			 u8 **req_payload_out, u32 *req_payload_len_out, u8 *resp_buf,
			 size_t *resp_size)
{
	struct obp_header *hdr = (struct obp_header *)req_buf;
	struct obp_footer *footer;
	u8 *req_payload;
	u32 req_payload_len;

	*resp_size = 0;

	if (req_len < PROTOCOL_MIN_LEN) {
		xil_printf("[PROTOCOL ERROR] Incomplete packet: received %d bytes, minimum %d "
			   "bytes\r\n",
			   req_len, PROTOCOL_MIN_LEN);
		return -1;
	}

	if ((hdr->protocol_version != 0x1100) || (hdr->start_bytes != 0xC0C1)) {
		xil_printf("[PROTOCOL ERROR] Invalid protocol version: 0x%X\r\n",
			   hdr->protocol_version);
		obp_nack(hdr, OBP_ERRNO_BAD_PROTOCOL, resp_buf, resp_size);
		return -1;
	}

	if (hdr->bytes_remaining < PROTOCOL_END_LEN) {
		xil_printf("[PROTOCOL ERROR] bytes_remaining too small: %u\r\n",
			   hdr->bytes_remaining);
		obp_nack(hdr, OBP_ERRNO_INCORRECT_PKT_LEN, resp_buf, resp_size);
		return -1;
	}

	if (hdr->bytes_remaining > PROTOCOL_RX_MAX_LEN) {
		xil_printf("[PROTOCOL ERROR] bytes_remaining too large: %u\r\n",
			   hdr->bytes_remaining);
		obp_nack(hdr, OBP_ERRNO_MSG_TO_LARGE, resp_buf, resp_size);
		return -1;
	}

	if (req_len < sizeof(struct obp_header) + hdr->bytes_remaining) {
		xil_printf("[PROTOCOL ERROR] truncated: got %d, need %d\r\n", req_len,
			   (unsigned int)(sizeof(struct obp_header) + hdr->bytes_remaining));
		obp_nack(hdr, OBP_ERRNO_MSG_TO_LARGE, resp_buf, resp_size);
		return -1;
	}

	req_payload_len = hdr->bytes_remaining - PROTOCOL_END_LEN;
	req_payload = req_buf + sizeof(struct obp_header);
	footer = (struct obp_footer *)(req_payload + req_payload_len);

	if (footer->footer != 0xC2C3C4C5) {
		xil_printf("[PROTOCOL ERROR] Invalid footer: 0x%X (expected 0xC2C3C4C5)\r\n",
			   footer->footer);
		obp_nack(hdr, OBP_ERRNO_BAD_FOOTER, resp_buf, resp_size);
		return -1;
	}

	switch (hdr->checksum_type) {
	case OBP_CHECKSUM_NONE: {
		break;
	}
	case OBP_CHECKSUM_MD5: {
		u8 computed[PROTOCOL_CHECKSUM_LEN];

		calculate_md5(req_buf, sizeof(struct obp_header) + req_payload_len, computed);
		if (memcmp(footer->checksum, computed, PROTOCOL_CHECKSUM_LEN) != 0) {
			xil_printf("[PROTOCOL ERROR] MD5 checksum mismatch\r\n");
			obp_nack(hdr, OBP_ERRNO_BAD_CHECKSUM, resp_buf, resp_size);
			return -1;
		}
		break;
	}
	default: {
		xil_printf("[PROTOCOL ERROR] Unsupported checksum type: %u\r\n",
			   hdr->checksum_type);
		obp_nack(hdr, OBP_ERRNO_UNKNOWN_CHECKSUM_TYPE, resp_buf, resp_size);
		return -1;
	}
	}

	*hdr_out = hdr;
	*req_payload_out = req_payload;
	*req_payload_len_out = req_payload_len;
	return 0;
}

int obp_handler(u8 *req_buf, u32 req_len, u8 *resp_buf, size_t *resp_size)
{
	struct obp_header *hdr;
	u8 *req_payload;
	u32 req_payload_len;
	int ret;

	if (obp_validate(req_buf, req_len, &hdr, &req_payload, &req_payload_len, resp_buf,
			  resp_size) < 0) {
		return -1;
	}

	/* Reset the response header before the handler runs -- several handlers
	 * write reply data (immediate_data, etc.) straight into resp_buf and
	 * then call obp_ack_immediate()/obp_ack_payload() with a NULL/omitted
	 * source, relying on it already being there. Giving them a zeroed
	 * header to start from keeps unused bytes deterministic.
	 */
	memset(resp_buf, 0, sizeof(struct obp_header));

	switch (hdr->message_type >> 20) {
	case 0x0: {
		if (hdr->message_type >= OBP_MSG_MCU_DFU_MODE_CMD &&
		    hdr->message_type <= OBP_MSG_FPGA_DFU_MODE_CMD) {
			ret = handle_dfu(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		} else {
			ret = handle_device(hdr, req_payload, req_payload_len, resp_buf,
					     resp_size);
		}
		break;
	}
	case 0x1: {
		if (hdr->message_type >= 0x180000) {
			ret = handle_calibration(hdr, req_payload, req_payload_len, resp_buf,
						  resp_size);
		} else {
			ret = handle_spectrometer(hdr, req_payload, req_payload_len, resp_buf,
						   resp_size);
		}
		break;
	}
	case 0x2: {
		ret = handle_gpio(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		break;
	}
	case 0x3: {
		ret = handle_strobe(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		break;
	}
	case 0x4: {
		ret = handle_temperature(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		break;
	}
	case 0x5: {
		ret = handle_spi_external(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		break;
	}
	case 0x6: {
		ret = handle_i2c_external(hdr, req_payload, req_payload_len, resp_buf, resp_size);
		break;
	}
	default: {
		ret = -1;
		break;
	}
	}

	if (ret == -1) {
		obp_nack(hdr, OBP_ERRNO_BAD_MSG_TYPE, resp_buf, resp_size);
	}

	return ret;
}
