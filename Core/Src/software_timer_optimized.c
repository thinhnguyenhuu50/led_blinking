/*
 * software_timer_optimized.c
 *
 *  Created on: Sep 21, 2025
 *      Author: thinh
 */

#include "software_timer_optimized.h"
#include "tim.h"

#define 		TIMER_PERIOD 	1 // 1ms

typedef struct {
	// Delta-encoded active list (MAIN-context owned)
	// Invariants:
	//  - For non-head nodes: node->delta is the gap after its predecessor.
	//  - For head: the *live* countdown is in head_remaining; node->delta is
	//    refreshed from head_remaining at the end of each timer_service().
	Timer *active_head;

	// Mirror of the current head's remaining ticks, decremented in ISR only.
	volatile uint32_t head_remaining;

	// Single-producer (main) → consumer (main via timer_service) stack of (re)arms.
	// We keep it main-only to avoid any pointer races with ISR.
	Timer *pending_arms;
} TimerState;

static TimerState g_tim = {0};

void timer_init(void) {
	HAL_TIM_Base_Start_IT(&htim2);

	g_tim.active_head   = NULL;
	g_tim.head_remaining = 0;
	g_tim.pending_arms  = NULL;
}

void timer_run(void) {
	// STRICT: Only decrement the head mirror.
	uint32_t hr = g_tim.head_remaining;
	if (hr > 0u) {
		g_tim.head_remaining = hr - 1u;
	}
}

static void main_delta_insert(Timer **phead, Timer *t, uint32_t ticks) {
	t->next  = NULL;
	t->delta = ticks;

	Timer *prev = NULL;
	Timer *cur  = *phead;

	// Special handling for head: its live remaining is in head_remaining
	uint32_t gap = cur ? g_tim.head_remaining : 0u;

	while (cur) {
		if (t->delta < gap) break;
		t->delta -= gap;
		prev = cur;
		cur  = cur->next;
		gap  = cur ? cur->delta : 0u; // after head, node->delta holds the gap
	}

	// Link t before cur
	t->next = cur;
	if (prev) {
		prev->next = t;
	} else {
		*phead = t;
	}

	// Adjust following node's gap
	if (cur) {
		if (prev == NULL) {
			// We inserted at head: split the previous head's remaining
			// cur will now follow t; its gap reduces by t->delta
			// But 'gap' currently equals the old remaining to cur.
			cur->delta = gap - t->delta;
		} else {
			// Insert in the interior (after head): standard delta split
			cur->delta -= t->delta;
		}
	}

	// If inserted at head, refresh head_remaining to new head gap.
	if (t == *phead) {
		g_tim.head_remaining = t->delta;
	}
}

static Timer* main_try_pop_due(void) {
	Timer *h = g_tim.active_head;
	if (!h) return NULL;

	if (g_tim.head_remaining != 0u) return NULL;

	// Pop head
	g_tim.active_head = h->next;
	h->next = NULL;
	h->flag = 1u;

	// New head: set head_remaining to its stored gap (if any)
	if (g_tim.active_head) {
		g_tim.head_remaining = g_tim.active_head->delta;
	} else {
		g_tim.head_remaining = 0u;
	}
	return h;
}


// Consume the whole pending stack (LIFO) and insert each into active list.
static void main_consume_pending(void) {
    Timer *stack = g_tim.pending_arms;
    g_tim.pending_arms = NULL;

    while (stack) {
        Timer *t = stack;
        stack = stack->next;
        t->next   = NULL;
        t->queued = 0u;

        uint32_t ticks = t->period_ticks;  // already in ticks
        main_delta_insert(&g_tim.active_head, t, ticks);
    }
}

// Refresh the stored head node's delta from the live mirror.
// Call at the end to keep list self-consistent for debugging/inspection.
static inline void main_refresh_head_delta(void) {
    if (g_tim.active_head) {
        g_tim.active_head->delta = g_tim.head_remaining;
    }
}

void timer_update_queue(void) {
    // 1) Pop all timers that are due at this tick (there may be multiple zero-distance insertions).
    while (main_try_pop_due() != NULL) {
        // no-op; flags were set in pop
    }

    // 2) Consume (re)arm requests and insert them.
    if (g_tim.pending_arms) {
        main_consume_pending();
    }

    // 3) Finalize: keep head node's delta in sync with the ISR mirror.
    main_refresh_head_delta();
}

void timer_set(Timer *t, uint32_t period_ms) {
    if (!t) return;

    t->period_ticks = period_ms / TIMER_PERIOD;
    t->flag = 0u;

    // Avoid double-enqueue if user calls timer_set twice before service runs.
    if (!t->queued) {
        t->queued = 1u;
        // push onto LIFO pending list (main-context only → no races with ISR)
        t->next = g_tim.pending_arms;
        g_tim.pending_arms = t;
    }
}

bool timer_is_expired(Timer *t) {
    if (!t) return false;
    if (t->flag) { t->flag = 0u; return true; }
    return false;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	timer_run();
}
