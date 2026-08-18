#ifndef WATCHDOG_H
#define WATCHDOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "xwdttb.h"
#include "xparameters.h"

#ifndef WDT_DEVICE_ID
#define WDT_DEVICE_ID XPAR_WDTTB_0_DEVICE_ID
#endif

typedef struct {
	XWdtTb drv;
	u8 running;
	u32 kick_count;
} wdt_handle_t;

void wdt_init(wdt_handle_t *h, u16 device_id);
int wdt_start(wdt_handle_t *h);
int wdt_stop(wdt_handle_t *h);
int wdt_kick(wdt_handle_t *h);
u8 wdt_is_running(const wdt_handle_t *h);
u32 wdt_get_kick_count(const wdt_handle_t *h);
void wdt_reset_kick_count(wdt_handle_t *h);

#ifdef __cplusplus
}
#endif

#endif /* WATCHDOG_H */
