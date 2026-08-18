#ifndef SPECTROMETER_H_
#define SPECTROMETER_H_
#include "xparameters.h"

#define SPECTROMETER_BASE_ADDR XPAR_DEVICE_CONTROLLER_HSR_BT_U_TOP_0_BASEADDR

#define SPECTROMETER_INTR_ID                                                                       \
	XPAR_MICROBLAZE_0_AXI_INTC_DEVICE_CONTROLLER_HSR_BT_U_TOP_0_INTERRUPT_INTR
#define SPECTROMETER_SPEC_RDY_INTR_ID                                                              \
	XPAR_MICROBLAZE_0_AXI_INTC_DEVICE_CONTROLLER_HSR_BT_U_TOP_0_SPEC_RDY_INTR

void spectrometer_acquire_data(u8 *buf);
void spectrometer_init(void);
#endif
