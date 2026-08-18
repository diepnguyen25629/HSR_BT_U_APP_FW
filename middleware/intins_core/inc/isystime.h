#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "ierror.h"
#include "ievent.h"

/* Maximum number of concurrent timers/timeouts. */
#define ISYSTIME_MAX_TIMERS	8

/*
 * Internal timer/timeout node. Obtain via itimer_create() or
 * isystime_set_timeout(). Do not modify fields directly.
 */
struct time_node {
	uint32_t	start_tick;
	uint32_t	period_ticks;
	void		(*callback)(struct time_node *);
	const char	*evt_base;	/* used only when callback is NULL */
	int		evt_id;		/* used only when callback is NULL */
	bool		repeat;
	bool		active;
	bool		used;
};

/*
 * Initialize system time. freq_hz must be >= 1000.
 * Must be called before any other isystime function.
 */
void isystime_init(uint32_t freq_hz);

/*
 * Increment the tick counter. Call from a hardware timer ISR at freq_hz.
 * This is the only isystime function safe to call from ISR.
 */
void isystime_handler(void);

/*
 * Process expired timers and timeouts. Call from the main loop or a task.
 * Must NOT be called from ISR.
 */
void isystime_process(void);

/*
 * Schedule a one-shot timeout that posts (base, id) after ms milliseconds.
 * The node is freed automatically when it fires.
 * Returns the node pointer (use to cancel), or NULL on pool exhaustion.
 */
struct time_node *isystime_set_timeout(const char *base, int id, uint32_t ms);

/*
 * Cancel a pending timeout and free its pool slot.
 * Safe to call after the timeout has already fired (no-op).
 */
void itimeout_delete(struct time_node *t);

/*
 * Allocate a repeating timer with a callback. Timer is stopped after alloc;
 * call itimer_start() to begin counting.
 * Returns the node pointer, or NULL on pool exhaustion.
 */
struct time_node *itimer_create(uint32_t period_ms,
				void (*cb)(struct time_node *));

/*
 * Free a timer. Stops it first if running.
 */
void itimer_delete(struct time_node *t);

/*
 * Start a stopped timer. Resets the countdown from the current tick.
 */
int itimer_start(struct time_node *t);

/*
 * Stop a running timer without freeing it.
 */
int itimer_stop(struct time_node *t);
