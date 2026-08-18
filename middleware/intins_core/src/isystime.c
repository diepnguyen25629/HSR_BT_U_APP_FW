#include "isystime.h"
#include <stdatomic.h>
#include <string.h>

struct isystime {
	atomic_uint	tick;
	uint32_t	freq;
};

static struct isystime s_systime;
static struct time_node s_timers[ISYSTIME_MAX_TIMERS];

void isystime_init(uint32_t freq_hz)
{
	atomic_init(&s_systime.tick, 0);
	s_systime.freq = freq_hz;
	memset(s_timers, 0, sizeof(s_timers));
}

/* Called from ISR — only touches the atomic tick counter */
void isystime_handler(void)
{
	atomic_fetch_add_explicit(&s_systime.tick, 1, memory_order_relaxed);
}

static uint32_t ms_to_ticks(uint32_t ms)
{
	return ms * (s_systime.freq / 1000);
}

static struct time_node *alloc_node(void)
{
	for (int i = 0; i < ISYSTIME_MAX_TIMERS; i++) {
		if (!s_timers[i].used)
			return &s_timers[i];
	}
	return NULL;
}

/* Called from main loop — no ISR access to timer fields */
void isystime_process(void)
{
	uint32_t now = atomic_load_explicit(&s_systime.tick, memory_order_relaxed);

	for (int i = 0; i < ISYSTIME_MAX_TIMERS; i++) {
		struct time_node *n = &s_timers[i];

		if (!n->used || !n->active)
			continue;
		if ((now - n->start_tick) < n->period_ticks)
			continue;

		if (n->callback) {
			n->callback(n);
			if (n->repeat)
				n->start_tick = now;
			else {
				n->active = false;
				n->used   = false;
			}
		} else {
			/* timeout: post event and auto-free the node */
			ievent_post(n->evt_base, n->evt_id, 0);
			n->active = false;
			n->used   = false;
		}
	}
}

struct time_node *isystime_set_timeout(const char *base, int id, uint32_t ms)
{
	struct time_node *n = alloc_node();

	if (!n)
		return NULL;

	*n = (struct time_node){
		.used         = true,
		.active       = true,
		.repeat       = false,
		.callback     = NULL,
		.evt_base     = base,
		.evt_id       = id,
		.period_ticks = ms_to_ticks(ms),
		.start_tick   = atomic_load_explicit(&s_systime.tick,
						     memory_order_relaxed),
	};
	return n;
}

void itimeout_delete(struct time_node *t)
{
	/* Guard against double-free or post-fire cancel */
	if (t && t->used) {
		t->active = false;
		t->used   = false;
	}
}

struct time_node *itimer_create(uint32_t period_ms,
				void (*cb)(struct time_node *))
{
	struct time_node *n;

	if (!cb)
		return NULL;

	n = alloc_node();
	if (!n)
		return NULL;

	*n = (struct time_node){
		.used         = true,
		.active       = false,
		.repeat       = true,
		.callback     = cb,
		.period_ticks = ms_to_ticks(period_ms),
	};
	return n;
}

void itimer_delete(struct time_node *t)
{
	if (t && t->used) {
		t->active = false;
		t->used   = false;
	}
}

int itimer_start(struct time_node *t)
{
	if (!t || !t->used)
		return IERR_INVAL;
	t->start_tick = atomic_load_explicit(&s_systime.tick,
					     memory_order_relaxed);
	t->active = true;
	return IERR_OK;
}

int itimer_stop(struct time_node *t)
{
	if (!t || !t->used)
		return IERR_INVAL;
	t->active = false;
	return IERR_OK;
}
