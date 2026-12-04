#pragma once
#include <Arduino.h>
#include "calibration_data.h"

// Last two 2 KiB pages of the 512 KiB STM32G0B1RE, excluded by ldscript.ld.
class CalibrationFlash {
  static constexpr uint32_t START = 0x0807F000;
  static uint32_t address(unsigned slot) { return START + slot * 2048; }
public:
  void read(unsigned slot, calibration::Record& record) {
    memcpy(&record, reinterpret_cast<const void*>(address(slot)), sizeof(record));
  }
  bool erase(unsigned slot) {
    if (slot > 1 || FLASH_SIZE != 512 * 1024UL) return false;
    FLASH_EraseInitTypeDef operation{};
    operation.TypeErase = FLASH_TYPEERASE_PAGES;
    operation.Banks = FLASH_BANK_1;
    uint32_t base = FLASH_BASE;
#if defined(FLASH_DBANK_SUPPORT)
    if (address(slot) >= FLASH_BASE + FLASH_BANK_SIZE) {
      operation.Banks = FLASH_BANK_2;
      base += FLASH_BANK_SIZE;
    }
#endif
    operation.Page = (address(slot) - base) / FLASH_PAGE_SIZE;
    operation.NbPages = 1;
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    FLASH->SR = FLASH_SR_ERRORS | FLASH_SR_EOP;
    uint32_t error = 0;
    const bool result = HAL_FLASHEx_Erase(&operation, &error) == HAL_OK;
    HAL_FLASH_Lock();
    return result;
  }
  bool program(unsigned slot, unsigned offset, uint64_t word) {
    if (slot > 1 || offset >= sizeof(calibration::Record) || offset % 8) return false;
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    FLASH->SR = FLASH_SR_ERRORS | FLASH_SR_EOP;
    const bool result = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address(slot) + offset, word) == HAL_OK;
    HAL_FLASH_Lock();
    return result;
  }
};
