#include "app_modbus.h"
#include "internal_flash.h"
#include "main.h"

uint32_t last = 0;
uint16_t command = 0;
uint32_t byteSize = 0;
uint32_t wordSize = 0;
uint16_t status_format = 0;
modbusHandler_t ModbusH;
uint16_t ModbusDATA[5000];
uint16_t modbus_connected_flag = 0;
TaskHandle_t xHandle = NULL;
extern UART_HandleTypeDef huart1;
extern uint8_t flag_fc03;
extern uint8_t flag_fc06;
extern uint8_t flag_fc16;
extern volatile uint32_t taskHeartbeat[2];
extern volatile uint32_t lastHeartbeat[2];
extern uint16_t start_address;
extern uint16_t total_register;
extern IWDG_HandleTypeDef hiwdg;
extern uint16_t start_save_data;

// Float To Uint16
void FloatToUint16(float in_value, uint16_t *out_value) {
	uint32_t temp_int;

	memcpy(&temp_int, &in_value, sizeof(in_value));
	out_value[0] = (uint16_t) (temp_int >> 16);
	out_value[1] = (uint16_t) temp_int;
}

// Uint16 To Float
float Uint16ToFloat(const uint16_t *in_value) {
	float temp_float;
	uint32_t temp_int;

	temp_int = ((uint32_t) in_value[0] << 16) + in_value[1];
	memcpy(&temp_float, &temp_int, sizeof(temp_int));
	return temp_float;
}

// Uint16 To Uint32
uint32_t Uint16ToUint32(uint16_t high, uint16_t low) {
	return ((uint32_t) high << 16) | (uint32_t) low;
}
void PrintUartError(UART_HandleTypeDef *huart) {
	if (huart->ErrorCode != HAL_UART_ERROR_NONE) {
		printf("UART Error Code: 0x%08lX\r\n", (uint32_t) (huart->ErrorCode));
		if (huart->ErrorCode & HAL_UART_ERROR_PE)
			printf(" - Parity Error\r\n");
		if (huart->ErrorCode & HAL_UART_ERROR_NE)
			printf(" - Noise Error\r\n");
		if (huart->ErrorCode & HAL_UART_ERROR_FE)
			printf(" - Frame Error\r\n");
		if (huart->ErrorCode & HAL_UART_ERROR_ORE)
			printf(" - Overrun Error\r\n");
		if (huart->ErrorCode & HAL_UART_ERROR_DMA)
			printf(" - DMA Transfer Error\r\n");
	} else {
		printf("UART OK, no error.\r\n");
	}
}

//Send Firmware Version
static void Modbus_WriteStringToRegs(uint16_t start_addr, const char *str) {
	uint16_t i = 0U;
	uint16_t reg = 0U;

	while ((str[i] != '\0') && ((start_addr + (i / 2U)) < 5000U)) {
		if ((i % 2U) == 0U) {
			reg = ((uint16_t) (uint8_t) str[i] << 8);
			if (str[i + 1U] != '\0') {
				reg |= (uint16_t) (uint8_t) str[i + 1U];
			}
			ModbusDATA[start_addr + (i / 2U)] = reg;
		}
		i += 2U;
	}

	if ((strlen(str) % 2U) != 0U) {
		ModbusDATA[start_addr + (strlen(str) / 2U)] &= 0xFF00U;
	}
}

// BUTUH LANGSUNG DIISI KARENA TIDAK DISIMPAN DI FLASH (BELUM)
// struct t_data_log st_data_log;
// struct t_address_4500 st_address_4500;
// struct t_address_4700 st_address_4700;

#define MODBUS_STACK_SIZE 4096
StaticTask_t ModbusBuffer;
StackType_t ModbusStack[MODBUS_STACK_SIZE];
void ModbusThread(void *pvParameters) {
	configASSERT((uint32_t )pvParameters == 1UL);

	osDelay(1500);
	HAL_UART_Abort_IT(&huart1);
	HAL_UART_DeInit(&huart1);
	uint8_t BAUDRATE = 5;
	uint8_t SLAVE = 17;
	switch (BAUDRATE) {
	case 0:
		huart1.Init.BaudRate = 1200;
		break;
	case 1:
		huart1.Init.BaudRate = 2400;
		break;
	case 2:
		huart1.Init.BaudRate = 4800;
		break;
	case 3:
		huart1.Init.BaudRate = 9600;
		break;
	case 4:
		huart1.Init.BaudRate = 19200;
		break;
	case 5:
		huart1.Init.BaudRate = 38400;
		break;
	case 6:
		huart1.Init.BaudRate = 57600;
		break;
	case 7:
		huart1.Init.BaudRate = 115200;
		break;
	}
	HAL_UART_Init(&huart1);
	HAL_UART_Abort_IT(&huart1);
	HAL_UART_DeInit(&huart1);
	HAL_UART_Init(&huart1);
	ModbusH.port = &huart1;
	ModbusH.uModbusType = MB_SLAVE;
	huart1.Init.BaudRate = BAUDRATE;
	ModbusH.u8id = SLAVE; // For master it must be 0
	ModbusH.u16regs = ModbusDATA;
	ModbusH.u16regsize = sizeof(ModbusDATA) / sizeof(ModbusDATA[0]);
	ModbusH.u16timeOut = 1000;
	ModbusH.EN_Port = USART1_DE_GPIO_Port;
	ModbusH.EN_Pin = USART1_DE_Pin;
	ModbusH.xTypeHW = USART_HW;
	// Initialize Modbus library
	ModbusInit(&ModbusH);
	// Start capturing traffic on serial Port
	ModbusStart(&ModbusH);
	ModbusDATA[300] = 17;
	ModbusDATA[301] = 38400;
	// Firmare Version Send
	//aditional fluid and version
	Modbus_WriteStringToRegs(4800, FIRMWARE_VERSION);
	// First Time Data For Software ===================================================================

	for (;;) {
		// Send To Master (DONE)
		// FC03 & FC04
		if (flag_fc03 == 1) {
			if (command == UPDATE_FW_COMMAND) {
				ModbusDATA[500] = UPDATE_FW_COMMAND; //KIRIM BALIK
				printf("\ncommand send = %d\n", ModbusDATA[500]);
				if (status_format == 0) {
					formatDataWithCheck(USER_FLASH_START, USER_FLASH_END);
					HAL_IWDG_Refresh(&hiwdg);
					status_format = 1;
				}
			}
			flag_fc03 = 0;
		}
		// Receive From Master
		// FC06
		else if (flag_fc06 == 1) {
			if (start_address == 100) {
				printf("\ncommand receive = %d\n", ModbusDATA[100]);
				command = ModbusDATA[100];

				if (command == UPDATE_FW_COMMAND_DONE){
					NVIC_SystemReset();
				} else {
					/*MISRA C*/
				}
			}
			flag_fc06 = 0;
		}
		// FC16
		else if (flag_fc16 == 1) {
			if (start_address == 1000) {
				printf("\ntest\n");
				if (command == UPDATE_FW_COMMAND_READY) {
					printf("\nUPDATE_FW_COMMAND_READY\n");
					byteSize = Uint16ToUint32(ModbusDATA[1000],
							ModbusDATA[1001]);
					wordSize = Uint16ToUint32(ModbusDATA[1002],
							ModbusDATA[1003]);
					command = UPDATE_FW_UPLODING;
					start_save_data = 1;
				} else {
					/*MISRA C*/
				}
			} else if (start_address == 2000) {
				if (command == UPDATE_FW_UPLODING) {
					HAL_IWDG_Refresh(&hiwdg);
				} else {
					/*MISRA C*/
				}
			} else {
				/*MISRA C*/
			}

			/*if (modbus_connected_flag == IDLE){
			 if (command == UPDATE_FW_COMMAND) {
			 ModbusDATA[500] = UPDATE_FW_COMMAND; //KIRIM BALIK
			 modbus_connected_flag = VERIFICATION;
			 }
			 }
			 */
			flag_fc16 = 0;
		}

		// Check Modbus Thread is Running or Not
		if (HAL_GetTick() - last > 1000) {
			last = HAL_GetTick();
			//printf("Modbus Thread Is Running..\r\n");
		}

		// Check Error UART1
		if (huart1.ErrorCode != HAL_UART_ERROR_NONE) {
			PrintUartError(&huart1);
			HAL_UART_Abort_IT(&huart1);
			HAL_UART_DeInit(&huart1);
			HAL_UART_Init(&huart1);
			ModbusStart(&ModbusH);
		}
		/*
		 //TEST HANG
		 if (taskHeartbeat[TASK_MODBUS] >= 3000) {
		 while(1){
		 }
		 }
		 */
		taskHeartbeat[TASK_MODBUS] = taskHeartbeat[TASK_MODBUS] + 1U;
		if (taskHeartbeat[TASK_MODBUS] >= HEARTBEAT_MAX) {
			taskHeartbeat[TASK_MODBUS] = 0;
		}

		osDelay(1);
	}
}

void thread_modbus() {
	printf("\nModbus Thread............[Ready]\r\n");
	xHandle = xTaskCreateStatic(ModbusThread, "modbus", MODBUS_STACK_SIZE,
			(void*) 1, (osPriority_t) osPriorityNormal, ModbusStack,
			&ModbusBuffer);
}
