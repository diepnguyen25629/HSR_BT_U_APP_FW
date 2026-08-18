#pragma once

#include <stdint.h>
#include "ierror.h"

/*
 * Declare/define a named event base (a string constant used as event category).
 * Comparison is by pointer equality, so always use these macros — never pass
 * a runtime-constructed string as event base.
 *
 * In one .c file:   IEVENT_DEFINE_BASE(SENSOR_EVENT);
 * In .h files:      IEVENT_DECLARE_BASE(SENSOR_EVENT);
 */
#define IEVENT_DEFINE_BASE(name)	const char *const name = #name
#define IEVENT_DECLARE_BASE(name)	extern const char *const name

#define IEVENT_ANY_ID		(-1)	/* match any event id */
#define IEVENT_ANY_BASE		NULL	/* match any event base */

/* Maximum registered handlers. Increase if needed. */
#define IEVENT_MAX_HANDLERS	16

/* Maximum pending events in the queue. */
#define IEVENT_QUEUE_SIZE	40

/*
 * Event handler callback.
 * @arg:  user-supplied context pointer
 * @base: event base of the posted event
 * @id:   event id of the posted event
 * @data: pointer to inline event data, or NULL if none
 */
typedef void (*ievent_handler_fn)(void *arg, const char *base, int id,
				  uint32_t data);

/*
 * Initialize the event loop. Must be called before any other ievent function.
 */
int ievent_loop_create(void);

/*
 * Register a handler for (base, id).
 * Use IEVENT_ANY_BASE/IEVENT_ANY_ID wildcards as needed.
 * IEVENT_ANY_BASE requires IEVENT_ANY_ID.
 */
int ievent_handler_register(const char *base, int id,
			     ievent_handler_fn fn, void *arg);

/*
 * Unregister the first handler matching (base, id, fn).
 */
int ievent_handler_unregister(const char *base, int id, ievent_handler_fn fn);

/*
 * Post an event. Safe to call from ISR.
 * Pass 0 for data when unused. To pass a pointer, cast to uint32_t.
 */
int ievent_post(const char *base, int id, uint32_t data);

/*
 * Process one pending event and dispatch to matching handlers.
 * Call repeatedly from the main loop or a dedicated task.
 * Returns IERR_OK whether or not an event was processed.
 */
int ievent_loop_run(void);
