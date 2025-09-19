/*
 * software_timer.h
 *
 *  Created on: Sep 19, 2025
 *      Author: thinh
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

void timer_init();
void timer_set(int, int);
int timer_is_expired(int);

#endif /* INC_SOFTWARE_TIMER_H_ */
