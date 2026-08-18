#ifndef INTC_H
#define INTC_H

#include "xintc.h"
#include "xil_exception.h"

#define INTC_DEVICE_ID XPAR_INTC_0_DEVICE_ID

void intc_init(void);
XIntc *intc_get_instance(void);

#endif
