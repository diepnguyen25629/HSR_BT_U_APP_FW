#ifndef HWICAP_H_
#define HWICAP_H_

#include "xhwicap.h"

#define HWICAP_DEVICE_ID XPAR_HWICAP_0_DEVICE_ID
#define INTC_DEVICE_ID   XPAR_INTC_0_DEVICE_ID
#define HWICAP_IRPT_INTR XPAR_MICROBLAZE_0_AXI_INTC_AXI_HWICAP_0_IP2INTC_IRPT_INTR

#define HWICAP_BITSTREAM_LENGTH 8
#define HWICAP_WBSTAR_INDEX     4

enum hwicap_state {
	HWICAP_IDLE,
	HWICAP_TRANSFER,
	HWICAP_DONE,
	HWICAP_ERROR,
};
struct hwicap_dev {
	XHwIcap hwicap_instance;
	volatile enum hwicap_state state;
	u32 iprog_frame[HWICAP_BITSTREAM_LENGTH];
};

void hwicap_init(void);
int hwicap_goto(u32 addr);
int hwicap_get_config(u32 config_reg, u32 *reg_data);
int hwicap_get_boot_state(u32 *reg_data);

#endif /*HWICAP_H_*/
