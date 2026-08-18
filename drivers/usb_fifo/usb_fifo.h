#ifndef USB_FIFO_H_
#define USB_FIFO_H_

#include "obp_protocol.h"
#include "msgq.h"
#include "imacros.h"

#define USB_FIFO_REQUEST_DEV_ID  XPAR_AXI_FIFO_0_DEVICE_ID
#define USB_FIFO_REQUEST_INTR_ID                                                                   \
	XPAR_MICROBLAZE_0_AXI_INTC_TRANSMITER_AXI_FIFO_REQUEST_INTERRUPT_INTR

/* Response path: AXI DMA (MM2S, simple/direct-register mode -- no SG)
 * straight into gpif_master_0/s_axis_fx3, replacing the old
 * axi_fifo_response IP (removed from the block design).
 */
#define USB_FIFO_DMA_DEV_ID XPAR_AXIDMA_0_DEVICE_ID

#define USB_FIFO_MSG_MAX_SIZE PROTOCOL_RX_MAX_LEN
#define USB_FIFO_QUEUE_SIZE   5
#define USB_FIFO_WORD_SIZE    2

#define USB_FIFO_IDLE_TICKS_MAX 1

MSGQ_DECLARE(usb_fifo_msgq);

#pragma pack(1)
struct usb_fifo_package {
	u32 len;
	u8 data[ROUND_UP(USB_FIFO_MSG_MAX_SIZE, sizeof(uint32_t))];
};
#pragma pack()

void usb_fifo_init(void);
int usb_fifo_send(const u8 *data_buffer, u32 byte_count);

#endif /* USB_FIFO_H_ */
