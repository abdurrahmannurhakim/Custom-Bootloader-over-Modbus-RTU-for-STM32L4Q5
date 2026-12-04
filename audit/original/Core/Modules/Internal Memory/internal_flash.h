/*
 * internal_flash.h
 *
 *  Created on: May 6, 2026
 *      Author: nurhakim
 */

#ifndef MODULES_INTERNAL_MEMORY_INTERNAL_FLASH_H_
#define MODULES_INTERNAL_MEMORY_INTERNAL_FLASH_H_

#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_flash.h"
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ================== CONFIGURATION ==================
// Pilih base address yang aman (di luar area program kamu!)
// Contoh: gunakan akhir flash atau sektor khusus user data
#define USER_FLASH_START      	0x08020000U
#define USER_FLASH_END        	0x080CEFFFU
#define USER_FLASH_SIGNATURE 	0x080CFFF8U

// Helper
uint32_t Flash_GetPage(uint32_t Addr);
uint32_t Flash_GetBank(uint32_t Addr);

// Core Functions
HAL_StatusTypeDef writeToInternalFlash(uint32_t address, const void* data, size_t size);
HAL_StatusTypeDef readFromInternalFlash(uint32_t address, void* data, size_t size);

// Optional: Erase single page
HAL_StatusTypeDef eraseFlashPage(uint32_t pageAddress);

uint8_t isFlashRangeEmpty(uint32_t startAddress, uint32_t endAddress);
uint8_t isFlashPageEmpty(uint32_t pageAddress);
HAL_StatusTypeDef formatDataWithCheck(uint32_t startAddress, uint32_t endAddress);

#ifdef __cplusplus
}
#endif

#endif /* MODULES_INTERNAL_MEMORY_INTERNAL_FLASH_H_ */
