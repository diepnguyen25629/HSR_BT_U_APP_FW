#include <string.h>
#include "xparameters.h"
#include "xintc.h"
#include "xil_printf.h"
#include "xil_assert.h"
#include "intc/intc.h"
#include "uart.h"
#include "obp_protocol.h"
#include "ievent.h"
#include "msgq.h"
#include "imacros.h"
#include "isystime.h"
#include "xil_io.h"

#define UART_BASE_ADDR  XPAR_EXTERNAL_CONTROLLER_TOP_UART_AXI_0_BASEADDR
#define UART_INT_IRQ_ID XPAR_MICROBLAZE_0_AXI_INTC_EXTERNAL_CONTROLLER_TOP_UART_AXI_0_O_INTR_INTR

#define UART_CTRL_OFFSET   0x00U
#define UART_STATUS_OFFSET 0x04U
#define UART_BAUD_OFFSET   0x08U
#define UART_CONF_OFFSET   0x0CU
#define UART_TXDR_OFFSET   0x10U
#define UART_RXDR_OFFSET   0x14U
#define UART_IRQEN_OFFSET  0x18U
#define UART_RTO_US_OFFSET 0x1CU

#define UART_CTRL_ENABLE     BIT(0)
#define UART_CTRL_PARITY_EN  BIT(1)
#define UART_CTRL_PARITY_ODD BIT(2)

#define UART_STATUS_RX_VALID    BIT(0)
#define UART_STATUS_TX_EMPTY    BIT(1)
#define UART_STATUS_PARITY_ERR  BIT(2)
#define UART_STATUS_FRAME_ERR   BIT(3)
#define UART_STATUS_OVERRUN_ERR BIT(4)
#define UART_STATUS_RTOF        BIT(5)

#define UART_CONF_DATA_8_BITS  0
#define UART_CONF_DATA_9_BITS  BIT(0)
#define UART_CONF_DATA_7_BITS  BIT(1)
#define UART_CONF_1_STOP_BIT   0
#define UART_CONF_0_5_STOP_BIT BIT(2)
#define UART_CONF_2_STOP_BIT   BIT(3)
#define UART_CONF_1_5_STOP_BIT (BIT(2) | BIT(3))

#define UART_RXVALID_IRQ_ENABLE BIT(0)
#define UART_TXEMPTY_IRQ_ENABLE BIT(1)
#define UART_RTO_IRQ_ENABLE     BIT(2)

MSGQ_DEFINE(uart_msgq, ROUND_UP(UART_MSG_MAX_SIZE, sizeof(uint32_t)), UART_MSG_QUEUE_SIZE,
	    sizeof(uint32_t));

struct uartlite uart;

static void uart_handler(void *arg)
{
	u32 reg_status;

	reg_status = Xil_In32(uart.uart_base + UART_STATUS_OFFSET);
	if (reg_status & UART_STATUS_RX_VALID) {
		if (uart.rx_pos < UART_MSG_MAX_SIZE - 1) {
			uart.rx_buf[uart.rx_pos++] =
				(u8)Xil_In32(uart.uart_base + UART_RXDR_OFFSET);
		} else {
			Xil_In32(uart.uart_base + UART_RXDR_OFFSET);
		}
	}

	if (reg_status & UART_STATUS_RTOF) {
		uart.rx_buf[uart.rx_pos] = 0;
		msgq_put(&uart_msgq, uart.rx_buf);
		uint32_t len = uart.rx_pos;
		ievent_post(PROTOCOL_BASE, PROTOCOL_UART_EVENT, len);
		uart.rx_pos = 0;
		Xil_Out32(uart.uart_base + UART_STATUS_OFFSET, UART_STATUS_RTOF);
	}
}

void uart_set_baudrate(uint32_t baudrate)
{
	Xil_Out32(uart.uart_base + UART_BAUD_OFFSET, baudrate);
}

void uart_set_recv_timeout(u32 us)
{
	Xil_Out32(uart.uart_base + UART_RTO_US_OFFSET, us);
}

void uart_init(uint32_t baudrate, uint32_t us)
{
	uart.uart_base = UART_BASE_ADDR;
	uart_set_baudrate(baudrate);
	uart_set_recv_timeout(us);
	Xil_Out32(uart.uart_base + UART_CONF_OFFSET, UART_CONF_DATA_8_BITS | UART_CONF_1_STOP_BIT);

	XIntc *intc = intc_get_instance();
	Xil_AssertVoid(XIntc_Connect(intc, UART_INT_IRQ_ID, (XInterruptHandler)uart_handler,
				     NULL) == XST_SUCCESS);

	XIntc_Enable(intc, UART_INT_IRQ_ID);
	uart.rx_pos = 0;
	Xil_Out32(uart.uart_base + UART_IRQEN_OFFSET,
		  UART_RXVALID_IRQ_ENABLE | UART_RTO_IRQ_ENABLE);
	Xil_Out32(uart.uart_base + UART_CTRL_OFFSET, UART_CTRL_ENABLE);

	ievent_handler_register(PROTOCOL_BASE, PROTOCOL_UART_EVENT, protocol_event_handler, NULL);
}

void uart_send(const u8 *buf, size_t size)
{
	u32 data;
	size_t i;

	for (i = 0; i < size; i++) {
		data = buf[i];
		while (!(Xil_In32(uart.uart_base + UART_STATUS_OFFSET) & UART_STATUS_TX_EMPTY))
			;
		Xil_Out32(uart.uart_base + UART_TXDR_OFFSET, data);
	}
}
