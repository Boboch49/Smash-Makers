#pragma once
#include <Arduino.h>
#include <string.h>
#include "shared_pwm.h"

// SKR Mini E3 V3 uniquement. Réserve TIM1, DMA1 canal 1, DMAMUX canal 0.
// PA8 = CH1 (bandeau), PA9 = CH2 (matrice), AF2.
// Double flux GRB 800 kHz par burst CCR1/CCR2, sans interruption masquée.
// Pas d'IRQ DMA : fin et erreurs surveillées dans poll().
class LedDma {
public:
  static constexpr uint16_t maxPixels = NUM_STRIP_LEDS;
  static_assert(maxPixels > 0 && maxPixels <= 1024, "Le DMA accepte de 1 a 1024 pixels par sortie");
  static_assert(maxPixels * 24UL * 2 + 644 < 65536UL, "Longueur DMA hors limite");
  const uint8_t *matrix = nullptr, *strip = nullptr;
  uint16_t matrixBytes = 0, stripBytes = 0;
  uint16_t budgetMa = 10000, otherMa = 2000;
  uint32_t estimatedMa = 0, frames = 0, errors = 0;
  uint8_t scale = 255;
  bool dirty = false, busy = false;

  void request() { dirty = true; }
  void poll() {
    if (busy) {
      if (DMA1->ISR & DMA_ISR_TEIF1) {
        stop(); ++errors; dirty = false; return;
      }
      if (!(DMA1->ISR & DMA_ISR_TCIF1)) {
        if ((uint32_t)(micros() - started) > 50000) { stop(); ++errors; dirty = false; }
        return;
      }
      stop(); ++frames;
    }
    if (!dirty || errors) return; // défaut verrouillé jusqu'au redémarrage
    dirty = false;
    const uint16_t count = matrixBytes > stripBytes ? matrixBytes : stripBytes;
    if (!count) return;
    if (count > maxPixels * 3) { ++errors; return; }
    uint32_t sum = 0;
    for (uint16_t i = 0; i < matrixBytes; ++i) sum += matrix[i];
    for (uint16_t i = 0; i < stripBytes; ++i) sum += strip[i];
    const uint32_t idle = (matrixBytes + stripBytes) / 3; // estimation 1 mA / pixel
    const uint32_t light = (sum * 20UL + 254) / 255;
    const uint32_t fixed = idle + otherMa;
    const uint32_t available = budgetMa > fixed ? budgetMa - fixed : 0;
    scale = light > available && light ? (uint8_t)((available * 255UL) / light) : 255;
    estimatedMa = fixed + (light * scale) / 255;
    const uint32_t period = SystemCoreClock / 800000UL;
    if (period < 20 || period > 65535) { ++errors; return; }
    const uint16_t t0 = (period * 32) / 100, t1 = (period * 64) / 100;
    uint32_t out = 0;
    for (uint16_t i = 0; i < count; ++i) {
      const uint8_t a = i < stripBytes ? (scale == 255 ? strip[i] : ((uint16_t)strip[i] * scale) / 255) : 0;
      const uint8_t b = i < matrixBytes ? (scale == 255 ? matrix[i] : ((uint16_t)matrix[i] * scale) / 255) : 0;
      for (uint8_t mask = 128; mask; mask >>= 1) {
        // Une sortie plus courte reste basse après son dernier pixel.
        samples[out++] = i < stripBytes ? (a & mask ? t1 : t0) : 0;
        samples[out++] = i < matrixBytes ? (b & mask ? t1 : t0) : 0;
      }
    }
    // >400 µs à zéro, plus marge de pipeline pour le preload du timer.
    memset(samples + out, 0, 644 * sizeof(uint16_t)); out += 644;
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_TIM1_CLK_ENABLE();
    DMA1_Channel1->CCR = 0;
    DMA1->IFCR = DMA_IFCR_CGIF1;
    DMAMUX1_Channel0->CCR = DMA_REQUEST_TIM1_UP;
    sharedPwmBegin();
    TIM1->DIER &= ~TIM_DIER_UDE;
    TIM1->PSC = 0; TIM1->ARR = period - 1;
    TIM1->CCR1 = 0; TIM1->CCR2 = 0;
    TIM1->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE |
                   (6UL << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
    TIM1->DCR = 13UL | TIM_DCR_DBL_0; // base CCR1 (index 13), burst de 2 registres

    TIM1->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E;
    TIM1->BDTR = TIM_BDTR_MOE;
    // PA9 is USART1_TX to the ESP32 in this release. Never change its AF.
    MODIFY_REG(GPIOA->MODER, 3UL << 16, 2UL << 16);
    MODIFY_REG(GPIOA->AFR[1], 0xFUL, 0x2UL);
    GPIOA->OTYPER &= ~(1UL << 8);
    GPIOA->OSPEEDR |= 3UL << 16;
    DMA1_Channel1->CPAR = (uint32_t)&TIM1->DMAR;
    DMA1_Channel1->CMAR = (uint32_t)samples;
    DMA1_Channel1->CNDTR = out;
    __DMB();
    DMA1_Channel1->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_PSIZE_0 |
                         DMA_CCR_MSIZE_0 | DMA_CCR_PL_1 | DMA_CCR_EN;
    TIM1->DIER = TIM_DIER_UDE;
    TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    started = micros(); busy = true;
  }
private:
  uint16_t samples[maxPixels * 24 * 2 + 644] = {};
  uint32_t started = 0;
  void stop() {
    TIM1->DIER &= ~TIM_DIER_UDE;
    DMA1_Channel1->CCR = 0; DMA1->IFCR = DMA_IFCR_CGIF1;
    TIM1->CCR1 = TIM1->CCR2 = 0; // CH3 and carrier remain running for audio
    busy = false;
  }
};
