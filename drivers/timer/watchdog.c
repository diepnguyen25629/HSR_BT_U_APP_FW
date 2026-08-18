#include "watchdog.h"
#include "xil_assert.h"

void wdt_init(wdt_handle_t *h, u16 device_id)
{
	XWdtTb_Config *cfg;

	Xil_AssertVoid(h != NULL);

	h->running = 0;
	h->kick_count = 0U;

	cfg = XWdtTb_LookupConfig(device_id);
	Xil_AssertVoid(cfg != NULL);

	Xil_AssertVoid(XWdtTb_CfgInitialize(&h->drv, cfg, cfg->BaseAddr) == XST_SUCCESS);
	Xil_AssertVoid(XWdtTb_SelfTest(&h->drv) == XST_SUCCESS);

	XWdtTb_Start(&h->drv);
	h->running = 1;
}

int wdt_start(wdt_handle_t *h)
{
	if (h == NULL) {
		return -1;
	}

	if (h->running) {
		return 0;
	}

	XWdtTb_Start(&h->drv);
	h->running = 1;
	h->kick_count = 0U;

	return 0;
}

int wdt_stop(wdt_handle_t *h)
{
	if (h == NULL) {
		return -1;
	}

	if (!h->running) {
		return 0;
	}

	XWdtTb_Stop(&h->drv);
	h->running = 0;

	return 0;
}

int wdt_kick(wdt_handle_t *h)
{
	if (h == NULL || !h->running) {
		return -1;
	}

	XWdtTb_RestartWdt(&h->drv);
	h->kick_count++;

	return 0;
}

u8 wdt_is_running(const wdt_handle_t *h)
{
	return h ? h->running : 0;
}

u32 wdt_get_kick_count(const wdt_handle_t *h)
{
	if (h == NULL) {
		return 0U;
	}
	return h->kick_count;
}

void wdt_reset_kick_count(wdt_handle_t *h)
{
	if (h != NULL) {
		h->kick_count = 0U;
	}
}
