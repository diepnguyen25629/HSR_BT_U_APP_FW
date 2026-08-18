
/************************ Include Definitions **********************/

#include "convert_type.h"

/************************ Define Definitions **********************/

/************************ Typedef Definitions **********************/

/************************ Variable Definitions **********************/

/************************ Function Definitions **********************/

/*
 * @Brief: Convert Floating Point to U8 Array
 */
void convert_floating_point_to_4byte(float temperature, u8 *indicate_float_value)
{
	myfloat union_data;
	union_data.f = temperature;
	indicate_float_value[0] = union_data.data4byte.byte[0];
	indicate_float_value[1] = union_data.data4byte.byte[1];
	indicate_float_value[2] = union_data.data4byte.byte[2];
	indicate_float_value[3] = union_data.data4byte.byte[3];
}

/*
 * @Brief: Convert U32 to U8 Array
 */
void convert_uint32_to_4byte(u32 value_uint32, u8 *indicate_uint32_value)
{
	myuint32 union_data;
	union_data.value32 = value_uint32;
	indicate_uint32_value[0] = union_data.data4byte.byte[0];
	indicate_uint32_value[1] = union_data.data4byte.byte[1];
	indicate_uint32_value[2] = union_data.data4byte.byte[2];
	indicate_uint32_value[3] = union_data.data4byte.byte[3];
}

/*
 * @Brief: Convert U16 to U8 Array
 */
void convert_uint16_to_2byte(u16 value_uint16, u8 *indicate_uint16_value)
{
	myuint16 union_data;
	union_data.value16 = value_uint16;
	indicate_uint16_value[0] = union_data.data2byte.byte[0];
	indicate_uint16_value[1] = union_data.data2byte.byte[1];
}

/*
 * @Brief: Convert U8 Array to Floating Point
 */
float convert_4byte_to_float(u8 *indicate_float_value)
{
	myfloat union_data;
	union_data.data4byte.byte[0] = indicate_float_value[0]; /* LSB */
	union_data.data4byte.byte[1] = indicate_float_value[1];
	union_data.data4byte.byte[2] = indicate_float_value[2];
	union_data.data4byte.byte[3] = indicate_float_value[3]; /* MSB */
	return union_data.f;
}

/*
 * @Brief: Convert U32 to U8 Array
 */
uint32_t convert_array_to_uint32(u8 *u8_data)
{
	myuint32 union_data;
	union_data.data4byte.byte[0] = u8_data[0];
	union_data.data4byte.byte[1] = u8_data[1];
	union_data.data4byte.byte[2] = u8_data[2];
	union_data.data4byte.byte[3] = u8_data[3];

	return union_data.value32;
}

/*
 * @Brief: Convert U8 Array to U16
 */
uint16_t convert_array_to_uint16(u8 *u8_data)
{
	myuint16 union_data;
	union_data.data2byte.byte[0] = u8_data[0];
	union_data.data2byte.byte[1] = u8_data[1];
	return union_data.value16;
}
