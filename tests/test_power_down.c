/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>

#include "../xbox360/power_down.h"

static struct xa_power_down pd;
static u32 elapsed, start, completed_at;
static bool finish_request;

static u32 fake_timebase(void)
{
	elapsed += TIMEBASE_TICKS_PER_MS;
	if (elapsed == completed_at) {
		xa_power_down_radio_sent(&pd, start + elapsed);
		if (finish_request)
			pd.done = pd.request;
	}
	return start + elapsed;
}

static void check(u32 from, u32 completes_ms, bool finished, u32 elapsed_ms)
{
	pd = (struct xa_power_down){ .request = 1 };
	elapsed = 0;
	start = from;
	completed_at = completes_ms * TIMEBASE_TICKS_PER_MS;
	finish_request = finished;

	xa_power_down_wait(&pd, start, fake_timebase);

	assert(pd.cancelled == (finished ? 0u : pd.request));
	assert(elapsed >= elapsed_ms * TIMEBASE_TICKS_PER_MS);
	assert(elapsed <= (elapsed_ms + 1) * TIMEBASE_TICKS_PER_MS);
}

int main(void)
{
	check(0, 5, true, 55);
	check(0, 90, false, 140); /* first controller sent, next transfer stuck */
	check(UINT32_MAX - 100, 90, false, 140);
	check(0, 0, false, 100); /* no successful OUT */
	return 0;
}
