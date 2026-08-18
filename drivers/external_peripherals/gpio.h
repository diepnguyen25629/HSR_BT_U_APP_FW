#ifndef GPIO_H__
#define GPIO_H__

#include "xil_types.h"

void gpio_init(void);
void gpio_set_output_enable_vector(u32 u32_value, u32 u32_mask);
u32 gpio_get_output_enable_vector(void);
u32 gpio_get_value_vector(void);
void gpio_set_value_vector(u32 u32_value, u32 u32_mask);
u8 gpio_get_num(void);

#endif
