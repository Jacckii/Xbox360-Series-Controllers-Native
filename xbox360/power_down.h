/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

#include "../core/compat.h"

#define POWER_DOWN_USB_WAIT_MS 100u
#define POWER_DOWN_RADIO_WAIT_MS 50u
#define TIMEBASE_TICKS_PER_MS 49875u

struct xa_power_down {
	volatile u32 request, done, cancelled;
	volatile u32 radio_until;
};

static inline void xa_power_down_radio_sent(struct xa_power_down *pd, u32 now)
{
	/* Keep zero as the sentinel when the timebase wraps. */
	__atomic_store_n(&pd->radio_until,
			 (now + POWER_DOWN_RADIO_WAIT_MS * TIMEBASE_TICKS_PER_MS) | 1,
			 __ATOMIC_RELAXED);
}

static inline void xa_power_down_wait(struct xa_power_down *pd, u32 start, u32 (*ticks)(void))
{
	const u32 request = pd->request;
	u32 deadline, now;

	while (__atomic_load_n(&pd->done, __ATOMIC_RELAXED) != request &&
	       ticks() - start < POWER_DOWN_USB_WAIT_MS * TIMEBASE_TICKS_PER_MS)
		;
	if (__atomic_load_n(&pd->done, __ATOMIC_ACQUIRE) != request)
		pd->cancelled = request;

	do {
		deadline = __atomic_load_n(&pd->radio_until, __ATOMIC_RELAXED);
		now = ticks();
	} while (deadline && (s32)(deadline - now) > 0 &&
		 now - start < (POWER_DOWN_USB_WAIT_MS + POWER_DOWN_RADIO_WAIT_MS) * TIMEBASE_TICKS_PER_MS);
}
