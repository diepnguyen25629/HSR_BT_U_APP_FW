#include "external_peripherals/gpio.h"
#include "xgpio.h"

#define GPIO_DEV_ID       XPAR_GPIO_0_DEVICE_ID
#define GPIO_CHANNEL      1
#define GPIO_DEFAULT_MASK 0x00000007U

#define GPIO_MAX_PIN 3

XGpio gpio_inst;

void gpio_init(void)
{
	XGpio_Config *config = NULL;

	config = XGpio_LookupConfig(GPIO_DEV_ID);
	Xil_AssertVoid(config != NULL);
	Xil_AssertVoid(XGpio_CfgInitialize(&gpio_inst, config, config->BaseAddress) == XST_SUCCESS);
	XGpio_SetDataDirection(&gpio_inst, GPIO_CHANNEL, 0);
	XGpio_DiscreteWrite(&gpio_inst, GPIO_CHANNEL, 0);
}

void gpio_set_output_enable_vector(u32 u32_value, u32 u32_mask)
{
	XGpio_SetDataDirection(&gpio_inst, GPIO_CHANNEL,
			       (u32_mask & (u32)GPIO_DEFAULT_MASK) & (~u32_value));
}

u32 gpio_get_output_enable_vector(void)
{
	u32 raw_val = XGpio_GetDataDirection(&gpio_inst, GPIO_CHANNEL);
	return ((u32)GPIO_DEFAULT_MASK & (~raw_val));
}

u32 gpio_get_value_vector(void)
{
	u32 raw_val = XGpio_DiscreteRead(&gpio_inst, GPIO_CHANNEL);
	return (GPIO_DEFAULT_MASK & raw_val);
}

void gpio_set_value_vector(u32 u32_value, u32 u32_mask)
{
	u32 current = XGpio_DiscreteRead(&gpio_inst, GPIO_CHANNEL);
	u32 new_val = (current & ~u32_mask) | (u32_value & u32_mask);
	XGpio_DiscreteWrite(&gpio_inst, GPIO_CHANNEL, new_val & GPIO_DEFAULT_MASK);
}

u8 gpio_get_num(void)
{
	return (u8)GPIO_MAX_PIN;
}
