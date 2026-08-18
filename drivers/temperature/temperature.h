#ifndef TEMPERATURE_H_
#define TEMPERATURE_H_

#include "xil_types.h"
#include "xparameters.h"

/* TEMPERATURE FPGA */
#define TEMPERATURE_FPGA_DEVICE_ID XPAR_TEMPERATURE_XADC_WIZ_0_DEVICE_ID

/* TMP112 I2C temperature sensor */
#define TMP112_I2C_ADDR  0x48
#define TMP112_BASE_ADDR XPAR_TEMPERATURE_AXI_IIC_TOP_0_BASEADDR
#define TMP112_INTC_ID   XPAR_MICROBLAZE_0_AXI_INTC_TEMPERATURE_AXI_IIC_TOP_0_IRQ_INTR

void temperature_init(void);
u16 temperature_get_raw(void);
float temperature_get_celsius(void);

s16 tmp112_get_raw(void);
float tmp112_get_celsius(void);

#endif /* TEMPERATURE_H_ */
