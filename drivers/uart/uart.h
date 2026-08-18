#ifndef UART_H
#define UART_H

#include "xil_types.h"
#include "imacros.h"
#include "msgq.h"
#include "obp_protocol.h"

#define UART_MSG_MAX_SIZE   PROTOCOL_RX_MAX_LEN
#define UART_MSG_QUEUE_SIZE 5
#define UART_BUF_ALIGN      (4U)
#define UART_BUF_SIZE_CAL   ROUND_UP(PROTOCOL_RX_MAX_LEN, UART_BUF_ALIGN)
#define UART_QUEUE_CAPACITY (3U)

#define BITS_PER_UART_BYTE   10U
#define UART_IDLE_BYTE_COUNT 4U

#define UART_TIMEOUT(baud) ((BITS_PER_UART_BYTE * UART_IDLE_BYTE_COUNT * 1000 * 1000) / (baud))

MSGQ_DECLARE(uart_msgq);

#define UART_BAUD 115200U
#define UART_RTO  UART_TIMEOUT(UART_BAUD)

struct uartlite {
	u8 rx_buf[UART_BUF_SIZE_CAL];
	size_t rx_pos;
	uint32_t uart_base;
};

void uart_init(uint32_t baudrate, uint32_t us);
void uart_set_recv_timeout(u32 us);
void uart_set_baudrate(uint32_t baudrate);
void uart_send(const u8 *buf, size_t size);

#endif /* UART_H */
