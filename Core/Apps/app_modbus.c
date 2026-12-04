#include "app_modbus.h"
#include "internal_flash.h"
#include "semphr.h"

modbusHandler_t ModbusH;
uint16_t ModbusDATA[5000];
extern UART_HandleTypeDef huart1;
extern IWDG_HandleTypeDef hiwdg;
/* Update state is owned exclusively by TaskModbusSlave. */
static uint16_t command;
static uint8_t erased;
static uint8_t active;
static uint8_t resetPending;
static uint32_t expectedBytes;
static uint32_t receivedBytes;
static uint8_t vectorBytes[8];
static uint8_t pendingWord[8];
static uint32_t pendingCount;
static uint32_t writeAddress;

static uint8_t UpdateFail(void) {
    active = 0U;
    erased = 0U;
    command = 0U;
    ModbusDATA[500] = 0U;
    return EXC_EXECUTE;
}

uint8_t BootloaderReadRequest(void) {
    if ((command == UPDATE_FW_COMMAND) && !erased) {
        active = 0U;
        if (formatDataWithCheck(USER_FLASH_START, USER_FLASH_LIMIT) != HAL_OK)
            return UpdateFail();
        erased = 1U;
        ModbusDATA[500] = UPDATE_FW_COMMAND;
    }
    return 0U;
}

uint8_t BootloaderCommand(uint16_t value) {
    if (value == UPDATE_FW_COMMAND) {
        command = value;
        active = 0U;
        erased = 0U;
        resetPending = 0U;
        ModbusDATA[500] = 0U;
        return 0U;
    }
    if (value == UPDATE_FW_COMMAND_READY) {
        if (!erased || active) return EXC_EXECUTE;
        command = value;
        return 0U;
    }
    if (value == UPDATE_FW_COMMAND_DONE) {
        uint32_t stack, entry;
        if (!active || receivedBytes != expectedBytes) return UpdateFail();
        memcpy(&stack, vectorBytes, 4U);
        memcpy(&entry, vectorBytes + 4U, 4U);
        if (!FirmwareVectorsValid(stack, entry, expectedBytes)) return UpdateFail();
        if (pendingCount != 0U &&
            writeToInternalFlash(writeAddress, pendingWord, pendingCount) != HAL_OK)
            return UpdateFail();
        /* Publish the initial vector doubleword last, after every other byte
         * has been programmed and read back. No reset on failed completion. */
        if (writeToInternalFlash(USER_FLASH_START, vectorBytes, 8U) != HAL_OK)
            return UpdateFail();
        active = 0U;
        erased = 0U;
        resetPending = 1U;
        return 0U;
    }
    return EXC_REGS_QUANT;
}

uint8_t BootloaderRegisters(uint16_t address, const uint16_t *regs, uint16_t count) {
    if (address == 1000U) {
        if ((count != 4U) || !erased || active || command != UPDATE_FW_COMMAND_READY)
            return EXC_EXECUTE;
        expectedBytes = ((uint32_t)regs[0] << 16) | regs[1];
        /* regs[2:3] is legacy wordSize; its unit is not specified by this
         * repository. byteSize is the authoritative bound. */
        if ((expectedBytes < 8U) || expectedBytes > USER_FLASH_LIMIT - USER_FLASH_START)
            return UpdateFail();
        receivedBytes = 0U;
        pendingCount = 0U;
        writeAddress = USER_FLASH_START + 8U;
        memset(vectorBytes, 0xFF, sizeof(vectorBytes));
        memset(pendingWord, 0xFF, sizeof(pendingWord));
        active = 1U;
        command = UPDATE_FW_UPLODING;
    } else if (address == 2000U) {
        if (!active || receivedBytes >= expectedBytes) return EXC_EXECUTE;
        uint32_t countBytes = (uint32_t)count * 2U;
        uint32_t remaining = expectedBytes - receivedBytes;
        /* Permit only the unused high byte of the final odd-length register. */
        if (countBytes > ((remaining + 1U) & ~1U)) return UpdateFail();
        if (countBytes > remaining) countBytes = remaining;
        for (uint32_t i = 0U; i < countBytes; ++i) {
            uint8_t value = (uint8_t)(regs[i / 2U] >> ((i % 2U) * 8U));
            if (receivedBytes < 8U) {
                vectorBytes[receivedBytes] = value;
            } else {
                pendingWord[pendingCount++] = value;
                if (pendingCount == 8U) {
                    if (writeToInternalFlash(writeAddress, pendingWord, 8U) != HAL_OK)
                        return UpdateFail();
                    writeAddress += 8U;
                    pendingCount = 0U;
                    memset(pendingWord, 0xFF, sizeof(pendingWord));
                }
            }
            ++receivedBytes;
        }
        HAL_IWDG_Refresh(&hiwdg);
    }
    return 0U;
}

void BootloaderAfterReply(void) {
    if (resetPending) {
        HAL_IWDG_Refresh(&hiwdg);
        NVIC_SystemReset();
    }
}

#define MODBUS_STACK_SIZE 4096U
static StaticTask_t ModbusBuffer;
static StackType_t ModbusStack[MODBUS_STACK_SIZE];
static void ModbusThread(void *argument) {
    (void)argument;
    osDelay(1500U);
    if (HAL_UART_Abort(&huart1) != HAL_OK || HAL_UART_DeInit(&huart1) != HAL_OK)
        Error_Handler();
    huart1.Init.BaudRate = 38400U;
    if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();
    ModbusH.port = &huart1;
    ModbusH.uModbusType = MB_SLAVE;
    ModbusH.u8id = 17U;
    ModbusH.u16regs = ModbusDATA;
    ModbusH.u16regsize = sizeof(ModbusDATA) / sizeof(ModbusDATA[0]);
    ModbusH.u16timeOut = 1000U;
    ModbusH.EN_Port = USART1_DE_GPIO_Port;
    ModbusH.EN_Pin = USART1_DE_Pin;
    ModbusH.xTypeHW = USART_HW;
    ModbusDATA[300] = 17U;
    ModbusDATA[301] = 38400U;
    const char *version = FIRMWARE_UNIQUE_STRING;
    size_t len = strlen(version);
    for (size_t i = 0U; i < len && i / 2U < 200U; i += 2U)
        ModbusDATA[4800U + i / 2U] = ((uint16_t)(uint8_t)version[i] << 8) |
            ((i + 1U < len) ? (uint8_t)version[i + 1U] : 0U);
    ModbusInit(&ModbusH);
    ModbusStart(&ModbusH);
    /* UART and update state now have one owner. The supervisor watches it. */
    vTaskSuspend(NULL);
    for (;;) osDelay(1000U);
}

void thread_modbus(void) {
    if (xTaskCreateStatic(ModbusThread, "modbus", MODBUS_STACK_SIZE, NULL,
        (UBaseType_t)osPriorityNormal, ModbusStack, &ModbusBuffer) == NULL)
        Error_Handler();
}
