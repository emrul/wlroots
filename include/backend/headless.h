#ifndef BACKEND_HEADLESS_H
#define BACKEND_HEADLESS_H

#include <time.h>

#include <wlr/backend/headless.h>
#include <wlr/backend/interface.h>

#define HEADLESS_DEFAULT_REFRESH (60 * 1000) // 60 Hz

struct wlr_headless_backend {
	struct wlr_backend backend;
	struct wl_event_loop *event_loop;
	struct wl_list outputs;
	struct wl_listener event_loop_destroy;
	bool started;
};

struct wlr_headless_output {
	struct wlr_output wlr_output;

	struct wlr_headless_backend *backend;
	struct wl_list link;

	struct wl_event_source *frame_timer;
	int frame_delay; // ms
	// The free-running presentation grid: the next absolute deadline (the
	// timer re-arms to this, never to now+delay, so the period stays exact)
	// and the exact mode period in nanoseconds (from the mode refresh in mHz).
	struct timespec next_tick;
	uint64_t period_ns;
	// The deadline that just fired: the presentation timestamp (never a
	// future time).
	struct timespec frame_tick;
};

struct wlr_headless_backend *headless_backend_from_backend(
	struct wlr_backend *wlr_backend);

#endif
