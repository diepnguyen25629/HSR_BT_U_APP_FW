#include "intc.h"
#include "xil_assert.h"

static XIntc interrupt_ctrl;

void intc_init(void)
{
	Xil_AssertVoid(XIntc_Initialize(&interrupt_ctrl, INTC_DEVICE_ID) == XST_SUCCESS);
	Xil_AssertVoid(XIntc_Start(&interrupt_ctrl, XIN_REAL_MODE) == XST_SUCCESS);

	Xil_ExceptionInit();
	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT,
				     (Xil_ExceptionHandler)XIntc_InterruptHandler, &interrupt_ctrl);
	Xil_ExceptionEnable();
}

XIntc *intc_get_instance(void)
{
	return &interrupt_ctrl;
}
