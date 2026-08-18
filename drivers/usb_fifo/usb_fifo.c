#include <stdio.h>
#include "xparameters.h"
#include "xil_exception.h"
#include "xstreamer.h"
#include "xil_cache.h"
#include "xllfifo.h"
#include "xaxidma.h"
#include "xintc.h"
#include "xil_assert.h"
#include "intc/intc.h"
#include "usb_fifo.h"
#include "convert_type.h"
#include "obp_protocol.h"
#include "ievent.h"
#include "imacros.h"
#include "msgq.h"
#include "isystime.h"
#include <sleep.h>

XLlFifo usb_fifo_request_instance;
static XAxiDma usb_tx_dma;

struct usb_fifo_package usb_fifo_pkt;

static struct {
	uint8_t rx_buf[ROUND_UP(USB_FIFO_MSG_MAX_SIZE, sizeof(uint32_t))];
	volatile uint16_t rx_len;
	uint32_t rx_sink;
} usb_fifo_dev;

MSGQ_DEFINE(usb_fifo_msgq, ROUND_UP(USB_FIFO_MSG_MAX_SIZE, sizeof(uint32_t)), USB_FIFO_QUEUE_SIZE,
	    sizeof(uint32_t));

static void usb_fifo_request_handler(XLlFifo *usb_fifo_instance);
static void usb_fifo_recv_handler(XLlFifo *usb_fifo_instance);
static void usb_fifo_error_handler(XLlFifo *usb_fifo_instance, u32 pending);

static void usb_fifo_rx_reset(void)
{
	usb_fifo_dev.rx_len = 0;
}

static void _usb_fifo_init(XLlFifo *usb_fifo_instance, u16 device_id, XIntc *intc_instance,
			   u8 intc_id, XInterruptHandler handler)
{
	XLlFifo_Config *config;

	config = XLlFfio_LookupConfig(device_id);
	Xil_AssertVoid(config != NULL);

	Xil_AssertVoid(XLlFifo_CfgInitialize(usb_fifo_instance, config, config->BaseAddress) ==
		       XST_SUCCESS);

	XLlFifo_Reset(usb_fifo_instance);
	XLlFifo_IntClear(usb_fifo_instance, 0xFFFFFFFF);
	Xil_AssertVoid(XLlFifo_Status(usb_fifo_instance) == 0x0);

	Xil_AssertVoid(XIntc_Connect(intc_instance, intc_id, handler, usb_fifo_instance) ==
		       XST_SUCCESS);

	XIntc_Enable(intc_instance, intc_id);

	XLlFifo_IntEnable(usb_fifo_instance, XLLF_INT_ALL_MASK);
}

/* Response path: AXI DMA (MM2S, simple mode) reads obp_resp_buf out of DDR3
 * and streams it straight into gpif_master_0/s_axis_fx3. No SG, no
 * interrupts -- usb_fifo_send() polls XAxiDma_Busy() itself.
 */
static void usb_fifo_dma_init(void)
{
	XAxiDma_Config *config;
	int timeout;

	config = XAxiDma_LookupConfig(USB_FIFO_DMA_DEV_ID);
	Xil_AssertVoid(config != NULL);

	Xil_AssertVoid(XAxiDma_CfgInitialize(&usb_tx_dma, config) == XST_SUCCESS);

	/* Bring the engine to a known HALTED state before the first transfer --
	 * XAxiDma_SimpleTransfer() fails with "Engine is busy" otherwise.
	 */
	XAxiDma_Reset(&usb_tx_dma);
	timeout = 500;
	while (!XAxiDma_ResetIsDone(&usb_tx_dma) && timeout > 0) {
		timeout--;
	}
	Xil_AssertVoid(timeout > 0);

	XAxiDma_IntrDisable(&usb_tx_dma, XAXIDMA_IRQ_ALL_MASK, XAXIDMA_DMA_TO_DEVICE);
}

void usb_fifo_init(void)
{
	XIntc *intc_instance;

	intc_instance = intc_get_instance();

	usb_fifo_dma_init();

	_usb_fifo_init(&usb_fifo_request_instance, USB_FIFO_REQUEST_DEV_ID, intc_instance,
		       USB_FIFO_REQUEST_INTR_ID, (XInterruptHandler)usb_fifo_request_handler);

	ievent_handler_register(PROTOCOL_BASE, PROTOCOL_USB_EVENT, protocol_event_handler, NULL);

	usb_fifo_rx_reset();
}

int usb_fifo_send(const u8 *data_buffer, u32 byte_count)
{

	Xil_DCacheFlushRange((UINTPTR)data_buffer, byte_count);
	usleep(10);
	u32 ret = XAxiDma_SimpleTransfer(&usb_tx_dma, (UINTPTR)data_buffer, byte_count,
			   XAXIDMA_DMA_TO_DEVICE);
	if ( ret != XST_SUCCESS) {
		return -1;
	}

	while (XAxiDma_Busy(&usb_tx_dma, XAXIDMA_DMA_TO_DEVICE)) {
	};

	return 0;
}

static void usb_fifo_request_handler(XLlFifo *usb_fifo_instance)
{
	u32 pending = XLlFifo_IntPending(usb_fifo_instance);

	while (pending) {
		if (pending & XLLF_INT_RC_MASK) {
			usb_fifo_recv_handler(usb_fifo_instance);
			XLlFifo_IntClear(usb_fifo_instance, XLLF_INT_RC_MASK);
		} else if (pending & XLLF_INT_ERROR_MASK) {
			usb_fifo_error_handler(usb_fifo_instance, pending);
			XLlFifo_IntClear(usb_fifo_instance, XLLF_INT_ERROR_MASK);
		} else {
			XLlFifo_IntClear(usb_fifo_instance, pending);
		}
		pending = XLlFifo_IntPending(usb_fifo_instance);
	}
}

static void usb_fifo_recv_handler(XLlFifo *usb_fifo_instance)
{
	myuint32 rx_word;
	u32 receive_length;
	myuint32 remaining;

	while (XLlFifo_iRxOccupancy(usb_fifo_instance)) {

		receive_length = XLlFifo_iRxGetLen(usb_fifo_instance) / USB_FIFO_WORD_SIZE;

		for (int i = 0; i < receive_length; i++) {
			rx_word.value32 = XLlFifo_RxGetWord(usb_fifo_instance);

			if (usb_fifo_dev.rx_len + USB_FIFO_WORD_SIZE <= USB_FIFO_MSG_MAX_SIZE) {
				u16 base = usb_fifo_dev.rx_len;
				usb_fifo_dev.rx_buf[base] = rx_word.data4byte.byte[0];
				usb_fifo_dev.rx_buf[base + 1] = rx_word.data4byte.byte[1];
				/*
				 * usb_fifo_dev.rx_buf[base + 2] = rx_word.data4byte.byte[2];
				 * usb_fifo_dev.rx_buf[base + 3] = rx_word.data4byte.byte[3];
				 */
				usb_fifo_dev.rx_len += USB_FIFO_WORD_SIZE;
			} else {
				/* usb_fifo_dev.rx_sink = rx_word.value32; */
				XLlFifo_RxReset(usb_fifo_instance);
			}
		}
	}

	if (usb_fifo_dev.rx_len > 0) {
		remaining.data4byte.byte[0] = usb_fifo_dev.rx_buf[PROTOCOL_HEADER_LEN];
		remaining.data4byte.byte[1] = usb_fifo_dev.rx_buf[PROTOCOL_HEADER_LEN + 1];
		remaining.data4byte.byte[2] = usb_fifo_dev.rx_buf[PROTOCOL_HEADER_LEN + 2];
		remaining.data4byte.byte[3] = usb_fifo_dev.rx_buf[PROTOCOL_HEADER_LEN + 3];

		msgq_put(&usb_fifo_msgq, usb_fifo_dev.rx_buf);
		uint16_t len = remaining.value32 + PROTOCOL_HEADER_LEN + PROTOCOL_BYTE_REMAIN_LEN;
		ievent_post(PROTOCOL_BASE, PROTOCOL_USB_EVENT, (uint32_t)len);
		usb_fifo_rx_reset();
	}
}

static void usb_fifo_error_handler(XLlFifo *usb_fifo_instance, u32 pending)
{
	if (pending & XLLF_INT_RPURE_MASK) {
		XLlFifo_RxReset(usb_fifo_instance);
	} else if (pending & XLLF_INT_RPORE_MASK) {
		XLlFifo_RxReset(usb_fifo_instance);
	} else if (pending & XLLF_INT_RPUE_MASK) {
		XLlFifo_RxReset(usb_fifo_instance);
	} else if (pending & XLLF_INT_TPOE_MASK) {
		XLlFifo_TxReset(usb_fifo_instance);
	} else if (pending & XLLF_INT_TSE_MASK) {
	}
}
