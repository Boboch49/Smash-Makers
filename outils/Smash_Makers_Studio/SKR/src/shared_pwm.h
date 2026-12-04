#pragma once
#include <Arduino.h>
// TIM1 common carrier: WS2812 CH1/CH2 and audio CH3. Never stopped per LED frame.
static inline uint32_t sharedPwmPeriod() { return SystemCoreClock / 800000UL; }
static inline void sharedPwmBegin() {
  static bool ready = false;
  if (ready) return;
  __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_TIM1_CLK_ENABLE();
  TIM1->CR1 = 0; TIM1->DIER = 0; TIM1->CCER = 0;
  TIM1->PSC = 0; TIM1->ARR = sharedPwmPeriod() - 1;
  TIM1->CCR1 = TIM1->CCR2 = TIM1->CCR3 = 0;
  TIM1->EGR = TIM_EGR_UG; TIM1->SR = 0; TIM1->BDTR = TIM_BDTR_MOE;
  TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
  ready = true;
}
