#include "internal_flash.h"
#include "main.h"
#include <string.h>

extern IWDG_HandleTypeDef hiwdg;

/* This partition ends on a 4-KiB boundary. Single-bank 8-KiB erase would
 * erase the neighbouring signature/configuration page, so fail closed. */
uint8_t Flash_LayoutSupported(void) {
    return (FLASH_SIZE == 0x100000U) &&
           ((FLASH->OPTR & FLASH_OPTR_DBANK) != 0U) &&
           ((SYSCFG->MEMRMP & SYSCFG_MEMRMP_FB_MODE) == 0U);
}

static uint8_t Flash_ReadRangeValid(uint32_t address, size_t size) {
    return (size != 0U) && (address >= FLASH_BASE) &&
           (address < FLASH_BASE + FLASH_SIZE) &&
           (size <= FLASH_BASE + FLASH_SIZE - address);
}

static uint8_t Flash_WriteRangeValid(uint32_t address, size_t size) {
    return Flash_LayoutSupported() && (size != 0U) &&
           (address >= USER_FLASH_START) && (address < USER_FLASH_LIMIT) &&
           (size <= USER_FLASH_LIMIT - address);
}

uint32_t Flash_GetPage(uint32_t address) {
    return ((address - FLASH_BASE) % FLASH_BANK_SIZE) / FLASH_PAGE_SIZE;
}

uint32_t Flash_GetBank(uint32_t address) {
    return (address < FLASH_BASE + FLASH_BANK_SIZE) ? FLASH_BANK_1 : FLASH_BANK_2;
}

static HAL_StatusTypeDef Flash_Prepare(void) {
    /* HAL has bounded waits; never spin forever before calling it. */
    if (__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY)) return HAL_BUSY;
    HAL_StatusTypeDef status = HAL_FLASH_Unlock();
    if (status == HAL_OK) __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
    return status;
}

HAL_StatusTypeDef eraseFlashPage(uint32_t address) {
    if ((address % FLASH_PAGE_SIZE != 0U) ||
        !Flash_WriteRangeValid(address, FLASH_PAGE_SIZE)) return HAL_ERROR;
    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t pageError = 0U;
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks = Flash_GetBank(address);
    erase.Page = Flash_GetPage(address);
    erase.NbPages = 1U;
    status = HAL_FLASHEx_Erase(&erase, &pageError);
    HAL_StatusTypeDef lockStatus = HAL_FLASH_Lock();
    if (status == HAL_OK) status = lockStatus;
    if ((status == HAL_OK) && !isFlashPageEmpty(address)) status = HAL_ERROR;
    return status;
}

/* Private primitive: public callers must validate their own permitted range. */
static HAL_StatusTypeDef Flash_ProgramBytes(uint32_t address, const void *data, size_t length) {
    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    const uint8_t *src = data;
    for (size_t i = 0U; i < length; i += 8U) {
        uint64_t value = UINT64_MAX;
        size_t count = (length - i < 8U) ? length - i : 8U;
        memcpy(&value, src + i, count);
        /* An erased-looking ECC word is not necessarily reprogrammable.
         * Always erase a new session; do not program all-ones padding. */
        if (*(volatile uint64_t *)(address + i) != UINT64_MAX) {
            status = HAL_ERROR;
            break;
        }
        if (value != UINT64_MAX) {
            status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address + i, value);
            if (status != HAL_OK) break;
        }
        if (*(volatile uint64_t *)(address + i) != value) {
            status = HAL_ERROR;
            break;
        }
    }
    HAL_StatusTypeDef lockStatus = HAL_FLASH_Lock();
    return (status == HAL_OK) ? lockStatus : status;
}

HAL_StatusTypeDef writeToInternalFlash(uint32_t address, const void *data, size_t length) {
    if ((data == NULL) || (length == 0U) || ((address & 7U) != 0U) ||
        !Flash_WriteRangeValid(address, length)) return HAL_ERROR;
    size_t padded = (length + 7U) & ~(size_t)7U;
    if (!Flash_WriteRangeValid(address, padded)) return HAL_ERROR;
    return Flash_ProgramBytes(address, data, length);
}

HAL_StatusTypeDef EnsureFirmwareSignature(void) {
    static const char signature[] = BOOTLOADER_SIGNATURE;
    const size_t programmedSize = (sizeof(signature) + 7U) & ~(size_t)7U;
    _Static_assert(sizeof(signature) == 65U, "Preserve the existing signature format");
    _Static_assert((USER_FLASH_SIGNATURE & 7U) == 0U, "Signature alignment");
    _Static_assert(USER_FLASH_SIGNATURE >= USER_FLASH_LIMIT, "Signature overlaps application");
    if (!Flash_ReadRangeValid(USER_FLASH_SIGNATURE, programmedSize)) return HAL_ERROR;

    /* Preserve an existing valid signature, including legacy padding bytes. */
    if (memcmp((const void *)USER_FLASH_SIGNATURE, signature, sizeof(signature)) == 0)
        return HAL_OK;

    /* Keep the original address and 64 ASCII characters plus NUL. The record
     * crosses a page boundary, which is allowed for doubleword programming.
     * Never erase either page: it may contain configuration belonging to the
     * main firmware. Check the complete 72-byte footprint before any write. */
    if (!Flash_LayoutSupported() ||
        !isFlashRangeEmpty(USER_FLASH_SIGNATURE, USER_FLASH_SIGNATURE + programmedSize))
        return HAL_ERROR;

    HAL_StatusTypeDef status = Flash_ProgramBytes(USER_FLASH_SIGNATURE, signature,
                                                sizeof(signature));
    if (status == HAL_OK &&
        memcmp((const void *)USER_FLASH_SIGNATURE, signature, sizeof(signature)) != 0)
        status = HAL_ERROR;
    return status;
}

/* Called before the scheduler. Only RDP0 -> RDP1 is ever requested.
 * All other encodings already represent RDP1 or RDP2; leave them intact. */
static HAL_StatusTypeDef EnsureRdpLevel1(void) {
    const uint32_t originalOptions = FLASH->OPTR;
    if ((originalOptions & FLASH_OPTR_RDP) != OB_RDP_LEVEL_0) return HAL_OK;
    if (!Flash_LayoutSupported()) return HAL_ERROR;

    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    status = HAL_FLASH_OB_Unlock();
    if (status == HAL_OK) {
        FLASH_OBProgramInitTypeDef options = {0};
        options.OptionType = OPTIONBYTE_RDP;
        options.RDPLevel = OB_RDP_LEVEL_1;
        HAL_IWDG_Refresh(&hiwdg);
        status = HAL_FLASHEx_OBProgram(&options);
        if (status == HAL_OK) {
            /* This checks the programmed register image, not activation.
             * Protection becomes active only after option-byte reload. */
            const uint32_t expectedOptions =
                (originalOptions & ~FLASH_OPTR_RDP) | OB_RDP_LEVEL_1;
            if (FLASH->OPTR != expectedOptions) {
                status = HAL_ERROR;
            } else {
                HAL_IWDG_Refresh(&hiwdg);
                status = HAL_FLASH_OB_Launch();
                /* A successful reload resets the MCU. Never report success
                 * if execution unexpectedly continues in this boot. */
                if (status == HAL_OK) status = HAL_ERROR;
            }
        }
    }
    /* Normally reached only on failure: do not leave programming unlocked. */
    HAL_StatusTypeDef optionLockStatus = HAL_FLASH_OB_Lock();
    HAL_StatusTypeDef flashLockStatus = HAL_FLASH_Lock();
    if (status == HAL_OK) status = optionLockStatus;
    if (status == HAL_OK) status = flashLockStatus;
    return status;
}

HAL_StatusTypeDef SetupFirmwareProtection(void) {
    HAL_StatusTypeDef status = EnsureFirmwareSignature();
    if (status != HAL_OK) return status;
    /* Also handles a reset/power interruption between signature programming
     * and RDP setup: an already valid signature must not skip RDP setup. */
    return EnsureRdpLevel1();
}

HAL_StatusTypeDef readFromInternalFlash(uint32_t address, void *data, size_t size) {
    if ((data == NULL) || !Flash_ReadRangeValid(address, size)) return HAL_ERROR;
    memcpy(data, (const void *)address, size);
    return HAL_OK;
}

/* All range APIs use an exclusive end address. */
uint8_t isFlashRangeEmpty(uint32_t start, uint32_t end) {
    if ((end <= start) || !Flash_ReadRangeValid(start, end - start)) return 0U;
    for (uint32_t p = start; p < end; ++p) {
        if (*(volatile const uint8_t *)p != 0xFFU) return 0U;
    }
    return 1U;
}

uint8_t isFlashPageEmpty(uint32_t address) {
    if ((address % FLASH_PAGE_SIZE) != 0U) return 0U;
    return isFlashRangeEmpty(address, address + FLASH_PAGE_SIZE);
}

HAL_StatusTypeDef formatDataWithCheck(uint32_t start, uint32_t end) {
    if ((end <= start) || (start % FLASH_PAGE_SIZE != 0U) ||
        (end % FLASH_PAGE_SIZE != 0U) ||
        !Flash_WriteRangeValid(start, end - start)) return HAL_ERROR;
    /* Erase the vector page first. A reset during update cannot boot the
     * partially received image. Even all-ones pages must have fresh ECC. */
    for (uint32_t p = start; p < end; p += FLASH_PAGE_SIZE) {
        HAL_IWDG_Refresh(&hiwdg);
        HAL_StatusTypeDef status = eraseFlashPage(p);
        if (status != HAL_OK) return status;
    }
    return HAL_OK;
}

uint8_t FirmwareVectorsValid(uint32_t stack, uint32_t reset, uint32_t imageSize) {
    uint8_t validStack = ((stack > 0x20000000U) && (stack <= 0x20050000U)) ||
                         ((stack > 0x10000000U) && (stack <= 0x10010000U));
    uint32_t entry = reset & ~1U;
    return validStack && ((stack & 7U) == 0U) && ((reset & 1U) != 0U) &&
           (imageSize >= 8U) && (imageSize <= USER_FLASH_LIMIT - USER_FLASH_START) &&
           (entry >= USER_FLASH_START + 8U) && (entry < USER_FLASH_START + imageSize);
}

uint8_t FirmwareIsBootable(void) {
    return FirmwareVectorsValid(*(volatile uint32_t *)USER_FLASH_START,
        *(volatile uint32_t *)(USER_FLASH_START + 4U), USER_FLASH_LIMIT - USER_FLASH_START);
}
