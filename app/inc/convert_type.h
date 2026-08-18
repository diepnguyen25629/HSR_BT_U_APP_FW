
#ifndef __CONVERT_TYPE_H
#define __CONVERT_TYPE_H

/************************ Include Definitions **********************/

#include <stdint.h>
#include <xil_types.h>

/************************ Define Definitions **********************/

/************************ Typedef Definitions **********************/

typedef union {
	float f;
	struct {
		/*
		 * Order is important.
		 * Here the members of the union data structure
		 * use the same memory (32 bits).
		 * The ordering is taken
		 * from the LSB to the MSB.
		 */
		u8 byte[4];
	} data4byte;
} myfloat;

typedef union {
	u32 value32;
	struct {
		/*
		 * Order is important.
		 * Here the members of the union data structure
		 * use the same memory (32 bits).
		 * The ordering is taken
		 * from the LSB to the MSB.
		 */
		u8 byte[4];
	} data4byte;
} myuint32;

typedef union {

	u16 value16;
	struct {
		/*
		 * Order is important.
		 * Here the members of the union data structure
		 * use the same memory (16 bits).
		 * The ordering is taken
		 * from the LSB to the MSB.
		 */
		u8 byte[2];
	} data2byte;
} myuint16;

/************************ Variable Definitions **********************/

/************************ Function Definitions **********************/

void convert_floating_point_to_4byte(float temperature, u8 *indicate_float_value);
void convert_uint32_to_4byte(u32 value_uint32, u8 *indicate_float_value);
void convert_uint16_to_2byte(u16 value_uint16, u8 *indicate_float_value);
float convert_4byte_to_float(u8 *indicate_float_value);
u32 convert_array_to_uint32(u8 *u8_data);
uint16_t convert_array_to_uint16(u8 *u8_data);
#endif
