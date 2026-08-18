#include <string.h>
#include "xparameters.h"
#include "xhwicap.h"
#include "xintc.h"
#include "xil_exception.h"
#include "xil_printf.h"
#include "xil_assert.h"
#include "hwicap.h"
#include "intc/intc.h"

static void hwicap_handler(void *callback_ref, u32 status_event, u32 word_count);

static const u32 iprog_cmd_template[HWICAP_BITSTREAM_LENGTH] = {
	0xFFFFFFFF, /* Dummy Word                              */
	0xAA995566, /* Sync Word                               */
	0x20000000, /* Type 1 NO OP                            */
	0x30020001, /* Write WBSTAR cmd                        */
	0x00000000, /* Warm boot start address (index 4)       */
	0x30008001, /* Write CMD                               */
	0x0000000F, /* Write IPROG                             */
	0x20000000, /* Type 1 NO OP                            */
};

struct hwicap_dev hwicap;

void hwicap_init(void)
{
	XIntc *intc_instance;
	XHwIcap_Config *config;

	memcpy(hwicap.iprog_frame, iprog_cmd_template, sizeof(u32) * HWICAP_BITSTREAM_LENGTH);

	config = XHwIcap_LookupConfig(HWICAP_DEVICE_ID);
	Xil_AssertVoid(config != NULL);

	Xil_AssertVoid(XHwIcap_CfgInitialize(&hwicap.hwicap_instance, config,
					     config->BaseAddress) == XST_SUCCESS);
	Xil_AssertVoid(XHwIcap_SelfTest(&hwicap.hwicap_instance) == XST_SUCCESS);

	intc_instance = intc_get_instance();
	Xil_AssertVoid(XIntc_Connect(intc_instance, HWICAP_IRPT_INTR,
				     (XInterruptHandler)XHwIcap_IntrHandler,
				     &hwicap.hwicap_instance) == XST_SUCCESS);

	XHwIcap_IntrEnable(&hwicap.hwicap_instance, XHI_IPIXR_WRP_MASK);
	XIntc_Enable(intc_instance, HWICAP_IRPT_INTR);

	XHwIcap_SetInterruptHandler(&hwicap.hwicap_instance, &hwicap.hwicap_instance,
				    (XHwIcap_StatusHandler)hwicap_handler);

	hwicap.state = HWICAP_IDLE;
}

int hwicap_goto(u32 addr)
{
	int status;

	if (hwicap.state != HWICAP_IDLE) {
		xil_printf("[HWICAP] Not idle, state=%d\r\n", hwicap.state);
		return -1;
	}

	xil_printf("[HWICAP] IPROG to addr: 0x%08lX\r\n", addr);

	hwicap.iprog_frame[HWICAP_WBSTAR_INDEX] = (u32)(addr >> 8);

	hwicap.state = HWICAP_TRANSFER;

	status = XHwIcap_DeviceWrite(&hwicap.hwicap_instance, hwicap.iprog_frame,
				     HWICAP_BITSTREAM_LENGTH);
	if (status != XST_SUCCESS) {
		xil_printf("[HWICAP] DeviceWrite failed\r\n");
		hwicap.state = HWICAP_IDLE;
		return -1;
	}

	while (hwicap.state == HWICAP_TRANSFER) {
	}

	if (hwicap.state == HWICAP_ERROR) {
		xil_printf("[HWICAP] Transfer error\r\n");
		hwicap.state = HWICAP_IDLE;
		return -1;
	}

	xil_printf("[HWICAP] IPROG triggered, rebooting...\r\n");
	hwicap.state = HWICAP_IDLE;
	return 0;
}

int hwicap_get_config(u32 config_reg, u32 *reg_data)
{
	if (reg_data == NULL) {
		return -1;
	}
	return (XHwIcap_GetConfigReg(&hwicap.hwicap_instance, config_reg, reg_data) == XST_SUCCESS)
		       ? 0
		       : -1;
}

int hwicap_get_boot_state(u32 *reg_data)
{
	if (reg_data == NULL) {
		return -1;
	}
	return (XHwIcap_GetConfigReg(&hwicap.hwicap_instance, XHI_BOOTSTS, reg_data) == XST_SUCCESS)
		       ? 0
		       : -1;
}

static void hwicap_handler(void *callback_ref, u32 status_event, u32 word_count)
{
	(void)callback_ref;
	(void)word_count;

	if (status_event != XST_HWICAP_WRITE_DONE) {
		xil_printf("[HWICAP] Handler error, event=0x%08lX\r\n", status_event);
		hwicap.state = HWICAP_ERROR;
	} else {
		hwicap.state = HWICAP_DONE;
	}
}
