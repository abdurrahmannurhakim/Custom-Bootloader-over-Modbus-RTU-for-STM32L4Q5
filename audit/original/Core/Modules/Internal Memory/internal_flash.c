/*
 * internal_flash.c
 *
 *  Created on: May 6, 2026
 *      Author: nurhakim
 */

#include "internal_flash.h"
#include "main.h"
#include "cmsis_os.h"   // jika pakai FreeRTOS

static HAL_StatusTypeDef Flash_WaitAndClearErrors(void) {
	HAL_StatusTypeDef status = HAL_OK;

	/* Tunggu sampai operasi selesai */
	while (__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY)) {
		// osDelay(1); // uncomment jika butuh di task RTOS
	}

	/* Clear semua error flag */
	__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
	return status;
}

uint32_t Flash_GetPage(uint32_t Addr) {
	return (Addr - FLASH_BASE) / FLASH_PAGE_SIZE;   // 2048 bytes
}

uint32_t Flash_GetBank(uint32_t Addr) {
	return (Addr < (FLASH_BASE + FLASH_BANK_SIZE)) ? FLASH_BANK_1 : FLASH_BANK_2;
}

/**
 * @brief Erase satu atau beberapa page
 */
HAL_StatusTypeDef eraseFlashPage(uint32_t pageAddress) {
	FLASH_EraseInitTypeDef EraseInitStruct = { 0 };
	uint32_t PageError = 0;

	HAL_FLASH_Unlock();
	Flash_WaitAndClearErrors();

	EraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
	EraseInitStruct.Banks = Flash_GetBank(pageAddress);
	EraseInitStruct.Page = Flash_GetPage(pageAddress);
	EraseInitStruct.NbPages = 1;

	HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&EraseInitStruct, &PageError);

	HAL_FLASH_Lock();
	return status;
}

/**
 * @brief Hapus range address (harus align dengan page)
 */

/**
 * @brief Tulis data (byte-aligned, otomatis erase dulu jika diperlukan)
 *        Lebih aman & fleksibel: erase per page yang terlibat
 */
HAL_StatusTypeDef writeToInternalFlash(uint32_t address, const void *data, size_t length)
{
    if ((data == NULL) || (length == 0U))
    {
        return HAL_ERROR;
    }

    if ((address % 8U) != 0U)
    {
        return HAL_ERROR; /* STM32L4 double-word alignment */
    }

    HAL_StatusTypeDef status = HAL_OK;
    const uint8_t *pData = (const uint8_t *)data;

    HAL_FLASH_Unlock();
    Flash_WaitAndClearErrors();

    for (size_t i = 0U; i < length; i += 8U)
    {
        uint64_t data_doubleword = 0xFFFFFFFFFFFFFFFFULL;
        size_t copy_len = ((length - i) >= 8U) ? 8U : (length - i);

        memcpy(&data_doubleword, &pData[i], copy_len);

        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                                   address + (uint32_t)i,
                                   data_doubleword);
        if (status != HAL_OK)
        {
            break;
        }
    }

    HAL_FLASH_Lock();
    return status;
}

/**
 * @brief Baca data (sangat cepat, tidak perlu unlock)
 */
HAL_StatusTypeDef readFromInternalFlash(uint32_t address, void *data,
		size_t size) {
	if ((size == 0U) || (data == NULL)) {
		return HAL_ERROR;
	}

	memcpy(data, (const void*) address, size);
	return HAL_OK;
}

uint8_t isFlashRangeEmpty(uint32_t startAddress, uint32_t endAddress) {
	if (startAddress >= endAddress) {
		return false;
	}

	// Gunakan pointer 32-bit untuk kecepatan
	const uint32_t *p = (const uint32_t*) startAddress;
	uint32_t words = (endAddress - startAddress + 3) / 4;  // ceiling ke word

	for (uint32_t i = 0; i < words; i++) {
		if (p[i] != 0xFFFFFFFFUL) {
			return false;
		}
	}
	return true;
}

/**
 * @brief Cek satu page kosong
 */
uint8_t isFlashPageEmpty(uint32_t pageAddress) {
	// Pastikan align dengan page size
	if (pageAddress % FLASH_PAGE_SIZE != 0) {
		pageAddress &= ~(FLASH_PAGE_SIZE - 1);  // align ke bawah
	}

	return isFlashRangeEmpty(pageAddress, pageAddress + FLASH_PAGE_SIZE);
}

HAL_StatusTypeDef formatDataWithCheck(uint32_t startAddress,
		uint32_t endAddress) {
	if (startAddress >= endAddress || (startAddress % FLASH_PAGE_SIZE) != 0U) {
		printf("ERROR: Alamat harus kelipatan %lu bytes\r\n",
				(unsigned long) FLASH_PAGE_SIZE);
		return HAL_ERROR;
	}

	if (startAddress < 0x08020000U) {
		printf("WARNING: Alamat terlalu rendah! Bisa menghapus firmware!\r\n");
	}

	uint8_t isEmpty = isFlashRangeEmpty(startAddress, endAddress);

	if (isEmpty != 0U) {
		return HAL_OK;
		printf("Device kosong\r\n");
	} else {
		printf("Device ada isinya -> akan dihapus\r\n");
	}
/*
	printf("Menghapus area: 0x%08lX - 0x%08lX (%lu KB)...\r\n",
			(unsigned long) startAddress, (unsigned long) (endAddress - 1U),
			(unsigned long) ((endAddress - startAddress) / 1024U));
*/
	HAL_FLASH_Unlock();
	Flash_WaitAndClearErrors();

	HAL_StatusTypeDef status = HAL_OK;
	uint32_t pageAddr = startAddress & ~(FLASH_PAGE_SIZE - 1U);

	while (pageAddr < endAddress) {
		status = eraseFlashPage(pageAddr);
		if (status != HAL_OK) {
			HAL_FLASH_Lock();
			printf("Format GAGAL! Error: 0x%08lX\r\n", (unsigned long) status);
			return status;
		}

		pageAddr += FLASH_PAGE_SIZE;
	}

	HAL_FLASH_Lock();

	printf("Format BERHASIL!\r\n");
	return HAL_OK;
}
