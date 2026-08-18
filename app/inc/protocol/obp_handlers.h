#ifndef OBP_HANDLERS_H_
#define OBP_HANDLERS_H_

#include <stddef.h>
#include "obp_protocol.h"

/*
 * Response-framing helpers (implemented in obp_core.c) -- every
 * handle_* function replies through these instead of touching
 * resp_buf directly for anything but immediate_data/payload bytes.
 *
 * Read commands (obp_ack, obp_ack_immediate, obp_ack_payload, obp_nack)
 * always write a response. Write commands (obp_ack_w, obp_nack_w) only
 * write a response when the request had OBP_FLAG_ACK_REQUESTED set --
 * *resp_size is set to 0 otherwise.
 */
int obp_ack(struct obp_header *hdr, u8 *resp_buf, size_t *resp_size);
int obp_ack_w(struct obp_header *hdr, u8 *resp_buf, size_t *resp_size);
int obp_ack_immediate(struct obp_header *hdr, const void *data, u8 len, u8 *resp_buf,
		       size_t *resp_size);
int obp_ack_payload(struct obp_header *hdr, const void *payload, u32 len, u8 *resp_buf,
		     size_t *resp_size);
int obp_nack(struct obp_header *hdr, u16 err_code, u8 *resp_buf, size_t *resp_size);
int obp_nack_w(struct obp_header *hdr, u16 err_code, u8 *resp_buf, size_t *resp_size);

/*
 * One handler per OBP message-type prefix group (see obp_protocol.h).
 * Each returns 0 on success (response already sent via the helpers
 * above), or -1 if hdr->message_type isn't one this handler
 * recognizes -- obp_handler() in obp_core.c NACKs on -1.
 */
int handle_device(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		   size_t *resp_size);
int handle_dfu(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		size_t *resp_size);
int handle_spectrometer(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size);
int handle_calibration(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			u8 *resp_buf, size_t *resp_size);
int handle_gpio(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		 size_t *resp_size);
int handle_strobe(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len, u8 *resp_buf,
		   size_t *resp_size);
int handle_temperature(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			u8 *resp_buf, size_t *resp_size);
int handle_spi_external(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size);
int handle_i2c_external(struct obp_header *hdr, u8 *req_payload, u32 req_payload_len,
			 u8 *resp_buf, size_t *resp_size);

/* Validate + dispatch a request. Writes the response into resp_buf and
 * sets *resp_size to its length (0 if none is due). Returns 0 on a
 * recognized message, -1 if the frame failed validation or no handler
 * recognized the message type.
 */
int obp_handler(u8 *req_buf, u32 req_len, u8 *resp_buf, size_t *resp_size);

#endif /* OBP_HANDLERS_H_ */
