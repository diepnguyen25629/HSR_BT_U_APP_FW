#include "temperature.h"
#include "xsysmon.h"
#include "xil_assert.h"
#include "external_peripherals/iic.h"

#define TMP112_REG_TEMP 0x00

static XSysMon temperature_fpga_inst;
static struct iic_dev tmp112_iic_dev = {TMP112_BASE_ADDR, TMP112_INTC_ID, 0, 0, 0, 0, 0};

void temperature_init(void)
{
	XSysMon_Config *config;

	config = XSysMon_LookupConfig(TEMPERATURE_FPGA_DEVICE_ID);
	Xil_AssertVoid(config != NULL);

	Xil_AssertVoid(XSysMon_CfgInitialize(&temperature_fpga_inst, config, config->BaseAddress) ==
		       XST_SUCCESS);
	Xil_AssertVoid(XSysMon_SelfTest(&temperature_fpga_inst) == XST_SUCCESS);

	/* Single channel mode, fixed on the on-chip temperature sensor,
	 * continuous sampling, default acquisition time.
	 */
	XSysMon_SetSequencerMode(&temperature_fpga_inst, XSM_SEQ_MODE_SINGCHAN);
	Xil_AssertVoid(XSysMon_SetSingleChParams(&temperature_fpga_inst, XSM_CH_TEMP, FALSE, FALSE,
						 FALSE) == XST_SUCCESS);

	iic_init(&tmp112_iic_dev);
}

u16 temperature_get_raw(void)
{
	return XSysMon_GetAdcData(&temperature_fpga_inst, XSM_CH_TEMP);
}

float temperature_get_celsius(void)
{
	return XSysMon_RawToTemperature(temperature_get_raw());
}

s16 tmp112_get_raw(void)
{
	struct iic_dev *dev = &tmp112_iic_dev;
	u8 reg = TMP112_REG_TEMP;
	u8 buf[2] = {0};

	if (iic_master_send(dev, TMP112_I2C_ADDR, &reg, 1) != 0) {
		return 0;
	}
	if (iic_master_recv(dev, TMP112_I2C_ADDR, buf, 2) != 0) {
		return 0;
	}

	/* 12-bit result left-justified in the 16-bit register; arithmetic
	 * shift sign-extends it back to a signed 12-bit value.
	 */
	return (s16)(((u16)buf[0] << 8) | buf[1]) >> 4;
}

float tmp112_get_celsius(void)
{
	return (float)tmp112_get_raw() * 0.0625f;
}
