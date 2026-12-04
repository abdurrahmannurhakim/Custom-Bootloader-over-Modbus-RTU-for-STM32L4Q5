#ifndef __APP_MODBUS_H
#define __APP_MODBUS_H

#include "main.h"
#include "cmsis_os.h"
#include "timers.h"
#include "../Modules/modbus/Modbus.h"
#include <string.h>

#define BitSet(a, b)					a |= 1 << b

#define LOAD_CONFIG						10000
#define SAVE_CONFIG						10001
#define CLEAR_ALL_DATA					10002
#define FACTORY_RESET					10003
#define RESTART_DEVICE					10004
#define RTC_SETTING						10005
#define LOAD_DATA_LOG					10006
#define ZERO_CALIBRATION				10008
#define SPAN_CALIBRATION				10009
#define ZERO_TRIM						10010
#define LOAD_DATA_LOG_PER_DAY			10011
#define UPDATE_FW_COMMAND				10012
#define UPDATE_FW_COMMAND_READY			10013
#define UPDATE_FW_COMMAND_DONE			10014
#define UPDATE_FW_UPLODING				255

#define DOWNLOAD_DATA_COMPLETE			0
#define DOWNLOAD_DATA_PER_DAY_COMPLETE	1


typedef enum {
	IDLE = 0, VERIFICATION = 1, UPDATE_FW = 2, DONE = 3
} UPDATE_FIRMWARE;

void thread_modbus(void);
uint8_t BootloaderReadRequest(void);
uint8_t BootloaderCommand(uint16_t value);
uint8_t BootloaderRegisters(uint16_t address, const uint16_t *regs, uint16_t count);
void BootloaderAfterReply(void);

#endif

