#ifndef PROFILE_H_
#define PROFILE_H_

#include "xil_types.h"

/*
 * Lightweight elapsed-time measurement on top of AXI Timer 0, counter 1.
 * Counter 1 is used (not counter 0) so this runs independently of
 * timer.c's counter 0 -- currently left disabled in main.c, but this
 * won't conflict with it if that ever gets enabled.
 *
 * Usage:
 *   u32 t0 = profile_get_cycles();
 *   ... work to measure ...
 *   u32 elapsed_us = profile_elapsed_us(t0);
 *
 * For breaking a span into several segments, capture profile_get_cycles()
 * at each checkpoint, subtract the raw cycle counts first, then convert
 * each segment with profile_cycles_to_us() -- converting to us before
 * subtracting loses precision to integer truncation on every segment.
 */

void profile_init(void);
u32 profile_get_cycles(void);
u32 profile_cycles_to_us(u32 cycles);
u32 profile_elapsed_us(u32 start_cycles);

#endif /* PROFILE_H_ */
