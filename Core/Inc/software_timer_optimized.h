/*
 * software_timer_optimized.h
 *
 *  Created on: Sep 21, 2025
 *      Author: thinh
 */

#ifndef INC_SOFTWARE_TIMER_OPTIMIZED_H_
#define INC_SOFTWARE_TIMER_OPTIMIZED_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct Timer {
    struct Timer *next;        // link on ACTIVE delta list (main-owned)
    uint32_t delta;            // ticks after its predecessor (main-owned; head's live time is mirrored in head_remaining)
    uint32_t period_ticks;     // set by timer_set()
    volatile uint8_t flag;     // set=1 when due; cleared by timer_take()
    volatile uint8_t queued;   // set by main before enqueue to pending; cleared by timer_service()
} Timer;

// Init internal state. Call once after HAL is ready.
void timer_init(void);

// Re/arm to fire after period_ms from *now*. Safe in main/thread context.
void timer_set(Timer *t, uint32_t period_ms);

// Poll+service in the main loop: pop all due timers, consume pending (re)arms,
// and maintain the delta list. Call as frequently as you can in the main loop.
void timer_update_queue(void);

// Check-and-clear "due" flag.
bool timer_is_expired(Timer *t);

#endif /* INC_SOFTWARE_TIMER_OPTIMIZED_H_ */
