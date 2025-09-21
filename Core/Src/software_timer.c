///*
// * software_timer.c
// *
// *  Created on: Sep 19, 2025
// *      Author: thinh
// */
//
//#include "software_timer.h"
//#include "tim.h"
//
//#define 					MAX_TIMER 		5
//#define 					TIMER_PERIOD	1 //1ms
//
//static struct {
//	int counter;
//	int flag;
//} timer[MAX_TIMER];
//
///* Private */
//void timer_run() {
//	for (int i = 0; i < MAX_TIMER; ++i) {
//		if (timer[i].counter > 0) {
//			--timer[i].counter;
//			if (timer[i].counter <= 0) {
//				timer[i].flag = 1;
//			}
//		}
//	}
//}
//
///* Public */
//void timer_init() {
//	HAL_TIM_Base_Start_IT(&htim2);
//}
//
//void timer_set(int index, int duration) {
//	timer[index].counter = duration/TIMER_PERIOD;
//	timer[index].flag = 0;
//}
//
//int timer_is_expired(int index) {
//	if (timer[index].flag == 1) {
//		return 1;
//	}
//	return 0;
//}
//
//void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
//	timer_run();
//}
//
//
