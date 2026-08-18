#ifndef MEASURE_TIME_H_
#define MEASURE_TIME_H_

#include "xil_types.h"

void measure_time_init(void);

/* Marks "now" -- pass the result to measure_time_elapsed_us() later. */
u32 measure_time_start(void);

/* Converts a raw tick count (e.g. a difference between two
 * measure_time_start() values you subtracted yourself) into microseconds. */
u32 measure_time_ticks_to_us(u32 ticks);

#endif /* MEASURE_TIME_H_ */
