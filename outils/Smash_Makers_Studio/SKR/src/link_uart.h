#pragma once
// Liaison SKR <-> ESP32 sur USART2 (connecteur TFT : TX2 PA2, RX2 PA3), sans aucune interruption.
//  - Reception : DMA circulaire, DMA1 canal 2 + DMAMUX1 canal 1 (requete USART2_RX), tampon de 1024 octets
//    lu par la boucle principale (remoteTick). A 921 600 bauds, 1024 octets = 11 ms de trafic continu.
//  - Emission : DMA, DMA1 canal 3 + DMAMUX1 canal 2 (requete USART2_TX), une trame a la fois.
//  - DMA1 canal 1 / DMAMUX1 canal 0 restent reserves au ruban LED (led_dma.h). L'audio SKR n'utilise pas de DMA.
//  - Ni l'USART2 ni ces canaux DMA n'activent d'interruption : rien ne peut retarder l'interruption moteurs
//    TIM2 (priorite 1). Les erreurs de ligne sont relevees par scrutation (pollErrors).
#include "link_protocol.h"
namespace link_uart {
constexpr uint16_t RX_SIZE = 1024;
constexpr uint16_t TX_SIZE = uint16_t(smash_wire::OVERHEAD) + smash_wire::MAX_PAYLOAD;
static uint8_t rxBuf[RX_SIZE];
static uint8_t txBuf[TX_SIZE];
static uint16_t rxRead = 0;
static bool started = false;
struct Counters { uint32_t frameErr = 0, noiseErr = 0, overrunErr = 0, txBusy = 0; uint16_t rxMax = 0; };
static Counters counters;

static inline uint16_t writePos() { return uint16_t((RX_SIZE - DMA1_Channel2->CNDTR) % RX_SIZE); }

static void begin(uint32_t baud) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();
  GPIO_InitTypeDef g = {};
  g.Pin = GPIO_PIN_2 | GPIO_PIN_3; g.Mode = GPIO_MODE_AF_PP; g.Pull = GPIO_PULLUP;
  g.Speed = GPIO_SPEED_FREQ_VERY_HIGH; g.Alternate = GPIO_AF1_USART2;
  HAL_GPIO_Init(GPIOA, &g);
  USART2->CR1 = 0;                                                   // USART arrete pendant la configuration
  USART2->BRR = (HAL_RCC_GetPCLK1Freq() + baud / 2) / baud;          // 64 MHz / 921600 -> 69 (927 536 bauds, +0,6 %)
  USART2->CR2 = 0;
  USART2->CR3 = USART_CR3_DMAR | USART_CR3_DMAT | USART_CR3_OVRDIS;  // DMA ; un debordement ne bloque pas la reception
  // Reception circulaire
  DMA1_Channel2->CCR = 0; DMA1->IFCR = DMA_IFCR_CGIF2;
  DMAMUX1_Channel1->CCR = DMA_REQUEST_USART2_RX;
  DMA1_Channel2->CPAR = (uint32_t)&USART2->RDR;
  DMA1_Channel2->CMAR = (uint32_t)rxBuf;
  DMA1_Channel2->CNDTR = RX_SIZE;
  DMA1_Channel2->CCR = DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_PL_1 | DMA_CCR_EN;
  // Emission (chaque trame relance le canal)
  DMA1_Channel3->CCR = 0; DMA1->IFCR = DMA_IFCR_CGIF3;
  DMAMUX1_Channel2->CCR = DMA_REQUEST_USART2_TX;
  DMA1_Channel3->CPAR = (uint32_t)&USART2->TDR;
  USART2->ICR = 0xFFFFFFFFu;
  USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;          // pas de RXNEIE / TXEIE / TCIE
  rxRead = writePos();
  started = true;
}
// Octets recus et pas encore lus ; garde la valeur maximale vue (LIEN_RXMAX dans VIVANT).
static uint16_t available() {
  if (!started) return 0;
  const uint16_t n = uint16_t((writePos() + RX_SIZE - rxRead) % RX_SIZE);
  if (n > counters.rxMax) counters.rxMax = n;
  return n;
}
static uint8_t read() { const uint8_t b = rxBuf[rxRead]; rxRead = uint16_t((rxRead + 1) % RX_SIZE); return b; }
// Emission precedente terminee (le DMA a tout remis a l'USART).
static bool txReady() { return started && (!(DMA1_Channel3->CCR & DMA_CCR_EN) || DMA1_Channel3->CNDTR == 0); }
static bool write(const uint8_t *d, uint16_t n) {
  if (!started || n == 0 || n > TX_SIZE) return false;
  if (!txReady()) { ++counters.txBusy; return false; }
  DMA1_Channel3->CCR = 0;
  memcpy(txBuf, d, n);
  DMA1->IFCR = DMA_IFCR_CGIF3;
  DMA1_Channel3->CMAR = (uint32_t)txBuf;
  DMA1_Channel3->CNDTR = n;
  DMA1_Channel3->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_PL_0 | DMA_CCR_EN;
  return true;
}
// Erreurs de ligne (trame, bruit, debordement) : comptees puis effacees.
static void pollErrors() {
  if (!started) return;
  const uint32_t isr = USART2->ISR;
  if (isr & USART_ISR_FE) { ++counters.frameErr; USART2->ICR = USART_ICR_FECF; }
  if (isr & USART_ISR_NE) { ++counters.noiseErr; USART2->ICR = USART_ICR_NECF; }
  if (isr & USART_ISR_ORE) { ++counters.overrunErr; USART2->ICR = USART_ICR_ORECF; }
}
}  // namespace link_uart
