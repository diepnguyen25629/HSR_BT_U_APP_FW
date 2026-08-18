#include "ievent.h"
#include "msgq.h"
#include "imacros.h"
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

struct ievent_post {
	const char	*base;
	int		id;
	uint32_t	data;
};

struct ievent_handler {
	const char	*base;
	int		id;
	ievent_handler_fn fn;
	void		*arg;
	bool		used;
};

MSGQ_DEFINE_STATIC(s_eq, ROUND_UP(sizeof(struct ievent_post), 8), IEVENT_QUEUE_SIZE, 8);

static struct ievent_handler s_handlers[IEVENT_MAX_HANDLERS];

int ievent_loop_create(void)
{
	memset(s_handlers, 0, sizeof(s_handlers));
	msgq_reset(&s_eq);
	return IERR_OK;
}

int ievent_handler_register(const char *base, int id,
			    ievent_handler_fn fn, void *arg)
{
	if (!fn)
		return IERR_INVAL;
	if (base == IEVENT_ANY_BASE && id != IEVENT_ANY_ID)
		return IERR_INVAL;

	for (int i = 0; i < IEVENT_MAX_HANDLERS; i++) {
		if (s_handlers[i].used)
			continue;
		s_handlers[i].base = base;
		s_handlers[i].id   = id;
		s_handlers[i].fn   = fn;
		s_handlers[i].arg  = arg;
		s_handlers[i].used = true;
		return IERR_OK;
	}
	return IERR_NOMEM;
}

int ievent_handler_unregister(const char *base, int id, ievent_handler_fn fn)
{
	for (int i = 0; i < IEVENT_MAX_HANDLERS; i++) {
		struct ievent_handler *h = &s_handlers[i];

		if (!h->used || h->base != base || h->id != id || h->fn != fn)
			continue;
		h->used = false;
		return IERR_OK;
	}
	return IERR_NOENT;
}

int ievent_post(const char *base, int id, uint32_t data)
{
	struct ievent_post p;

	if (!base || id == IEVENT_ANY_ID)
		return IERR_INVAL;

	p.base = base;
	p.id   = id;
	p.data = data;

	return msgq_put_safe(&s_eq, &p) == 0 ? IERR_OK : IERR_BUSY;
}

static void dispatch(const struct ievent_post *p)
{
	for (int i = 0; i < IEVENT_MAX_HANDLERS; i++) {
		struct ievent_handler *h = &s_handlers[i];

		if (!h->used)
			continue;
		/* wildcard base matches everything */
		if (h->base != IEVENT_ANY_BASE && h->base != p->base)
			continue;
		/* wildcard id matches all ids within the base */
		if (h->id != IEVENT_ANY_ID && h->id != p->id)
			continue;
		h->fn(h->arg, p->base, p->id, p->data);
	}
}

int ievent_loop_run(void)
{
	const struct ievent_post *p;

	p = msgq_peek(&s_eq);
	if (!p) {
		return IERR_OK;
	}
	dispatch(p);
	msgq_skip(&s_eq);
	return IERR_OK;
}
