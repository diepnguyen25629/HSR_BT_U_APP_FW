#pragma once

#include <stdint.h>

/* Round x up to the next multiple of align (align must be a power of 2) */
#define ROUND_UP(x, align) \
	((((unsigned long)(x) + ((unsigned long)(align) - 1)) / (unsigned long)(align)) * \
	 (unsigned long)(align))

#define BIT(x)	(1UL << (x))

#define LO8(x)	(uint8_t)((x) & 0xFF)
#define HI8(x)	(uint8_t)((x) >> 8 & 0xFF)

#define TO_U16(hi, lo) \
	(uint16_t)(((uint16_t)(hi) << 8 & 0xFF00) | ((uint16_t)(lo) & 0x00FF))

#define TO_U32(b3, b2, b1, b0) \
	(uint32_t)((((uint32_t)(b3) << 24) & 0xFF000000) | \
		   (((uint32_t)(b2) << 16) & 0x00FF0000) | \
		   (((uint32_t)(b1) <<  8) & 0x0000FF00) | \
		    ((uint32_t)(b0)        & 0x000000FF))
