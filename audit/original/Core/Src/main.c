/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "gui.h"
#include "app_modbus.h"
#include "internal_flash.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
typedef StaticTask_t osStaticThreadDef_t;
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define APP_START_ADDRESS 0x08020000U // Alamat start main firmware MVR
#define BOOTLOADER_SIGNATURE "012d24a19088a885867adeb5019103b56e356de5dad2e9c4a800a8a7b404f08b"
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
IWDG_HandleTypeDef hiwdg;

SPI_HandleTypeDef hspi2;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;

/* Definitions for TaskSupervisor */
osThreadId_t TaskSupervisorHandle;
uint32_t TaskSupervisorBuffer[256];
osStaticThreadDef_t TaskSupervisorControlBlock;
const osThreadAttr_t TaskSupervisor_attributes = { .name = "TaskSupervisor",
		.cb_mem = &TaskSupervisorControlBlock, .cb_size =
				sizeof(TaskSupervisorControlBlock), .stack_mem =
				&TaskSupervisorBuffer[0], .stack_size =
				sizeof(TaskSupervisorBuffer), .priority =
				(osPriority_t) osPriorityNormal, };
/* USER CODE BEGIN PV */
uint8_t test_bootloader = 0;
uint8_t get_response = 0;
volatile uint32_t taskHeartbeat[2];
volatile uint32_t lastHeartbeat[2];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI2_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_IWDG_Init(void);
void StartTaskSupervisor(void *argument);

/* USER CODE BEGIN PFP */
static void JumpToFirmware(uint32_t address);
uint8_t GPIO_ReadDebounced(GPIO_TypeDef *p_pGpioPort, uint16_t pin,
		uint32_t delay_count);
static void MX_USART1_UART_DeInit(void);
static void MX_USART3_UART_DeInit(void);
static void MX_SPI2_DeInit(void);
static void MX_GPIO_DeInit(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif
PUTCHAR_PROTOTYPE {
	HAL_UART_Transmit(&huart3, (uint8_t*) &ch, 1, HAL_MAX_DELAY);
	return ch;
}
/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_USART1_UART_Init();
	MX_SPI2_Init();
	MX_USART3_UART_Init();
	MX_IWDG_Init();
	/* USER CODE BEGIN 2 */
	printf("TEST BOOTLOADER\r\n");
	test_bootloader = GPIO_ReadDebounced(GPIOC, GPIO_PIN_14, 100U);
	uint8_t isEmpty = isFlashRangeEmpty(USER_FLASH_START, USER_FLASH_END);
	uint8_t SIGisEmpty = isFlashRangeEmpty(USER_FLASH_SIGNATURE,
			USER_FLASH_SIGNATURE + sizeof(BOOTLOADER_SIGNATURE));

	if (SIGisEmpty != 0U) {
		printf("SIGNATURE EMPTY\r\n");
		writeToInternalFlash(USER_FLASH_SIGNATURE, BOOTLOADER_SIGNATURE,
				sizeof(BOOTLOADER_SIGNATURE) + 1);
	}

	if (test_bootloader != 0 && isEmpty == 0U) {
		// =========================
		// JUMP KE MAIN FIRMWARE
		// =========================

		MX_SPI2_DeInit();
		MX_USART1_UART_DeInit();
		MX_USART3_UART_DeInit();
		MX_GPIO_DeInit();

		__disable_irq();

		for (int i = 0; i < 8; i++) {
			NVIC->ICER[i] = 0xFFFFFFFF;
			NVIC->ICPR[i] = 0xFFFFFFFF;
		}

		JumpToFirmware(APP_START_ADDRESS);

		while (1)
			; // safety
	} else {
		/*MISRA*/
	}

	HAL_Delay(100);
	GUIInit();

	/* USER CODE END 2 */

	/* Init scheduler */
	osKernelInitialize();

	/* USER CODE BEGIN RTOS_MUTEX */

	/* USER CODE END RTOS_MUTEX */

	/* USER CODE BEGIN RTOS_SEMAPHORES */

	/* USER CODE END RTOS_SEMAPHORES */

	/* USER CODE BEGIN RTOS_TIMERS */

	/* USER CODE END RTOS_TIMERS */

	/* USER CODE BEGIN RTOS_QUEUES */

	/* USER CODE END RTOS_QUEUES */

	/* Create the thread(s) */
	/* creation of TaskSupervisor */
	TaskSupervisorHandle = osThreadNew(StartTaskSupervisor, NULL,
			&TaskSupervisor_attributes);

	/* USER CODE BEGIN RTOS_THREADS */

	thread_modbus();

	/* USER CODE END RTOS_THREADS */

	/* USER CODE BEGIN RTOS_EVENTS */

	/* USER CODE END RTOS_EVENTS */

	/* Start scheduler */
	osKernelStart();

	/* We should never get here as control is now taken by the scheduler */
	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
	}
	/* USER CODE END WHILE */

	/* USER CODE BEGIN 3 */

	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

	/** Configure the main internal regulator output voltage
	 */
	if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1)
			!= HAL_OK) {
		Error_Handler();
	}

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI
			| RCC_OSCILLATORTYPE_LSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.LSIState = RCC_LSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief IWDG Initialization Function
 * @param None
 * @retval None
 */
static void MX_IWDG_Init(void) {

	/* USER CODE BEGIN IWDG_Init 0 */

	/* USER CODE END IWDG_Init 0 */

	/* USER CODE BEGIN IWDG_Init 1 */

	/* USER CODE END IWDG_Init 1 */
	hiwdg.Instance = IWDG;
	hiwdg.Init.Prescaler = IWDG_PRESCALER_256;
	hiwdg.Init.Window = 4095;
	hiwdg.Init.Reload = 4095;
	if (HAL_IWDG_Init(&hiwdg) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN IWDG_Init 2 */

	/* USER CODE END IWDG_Init 2 */

}

/**
 * @brief SPI2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_SPI2_Init(void) {

	/* USER CODE BEGIN SPI2_Init 0 */

	/* USER CODE END SPI2_Init 0 */

	/* USER CODE BEGIN SPI2_Init 1 */

	/* USER CODE END SPI2_Init 1 */
	/* SPI2 parameter configuration*/
	hspi2.Instance = SPI2;
	hspi2.Init.Mode = SPI_MODE_MASTER;
	hspi2.Init.Direction = SPI_DIRECTION_2LINES;
	hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
	hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
	hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
	hspi2.Init.NSS = SPI_NSS_SOFT;
	hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
	hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
	hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
	hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	hspi2.Init.CRCPolynomial = 7;
	hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
	hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
	if (HAL_SPI_Init(&hspi2) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN SPI2_Init 2 */

	/* USER CODE END SPI2_Init 2 */

}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void) {

	/* USER CODE BEGIN USART1_Init 0 */

	/* USER CODE END USART1_Init 0 */

	/* USER CODE BEGIN USART1_Init 1 */

	/* USER CODE END USART1_Init 1 */
	huart1.Instance = USART1;
	huart1.Init.BaudRate = 9600;
	huart1.Init.WordLength = UART_WORDLENGTH_8B;
	huart1.Init.StopBits = UART_STOPBITS_1;
	huart1.Init.Parity = UART_PARITY_NONE;
	huart1.Init.Mode = UART_MODE_TX_RX;
	huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart1.Init.OverSampling = UART_OVERSAMPLING_16;
	huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
	huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
	if (HAL_UART_Init(&huart1) != HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8)
			!= HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8)
			!= HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN USART1_Init 2 */

	/* USER CODE END USART1_Init 2 */

}

/**
 * @brief USART3 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART3_UART_Init(void) {

	/* USER CODE BEGIN USART3_Init 0 */

	/* USER CODE END USART3_Init 0 */

	/* USER CODE BEGIN USART3_Init 1 */

	/* USER CODE END USART3_Init 1 */
	huart3.Instance = USART3;
	huart3.Init.BaudRate = 115200;
	huart3.Init.WordLength = UART_WORDLENGTH_8B;
	huart3.Init.StopBits = UART_STOPBITS_1;
	huart3.Init.Parity = UART_PARITY_NONE;
	huart3.Init.Mode = UART_MODE_TX_RX;
	huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart3.Init.OverSampling = UART_OVERSAMPLING_16;
	huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
	huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
	if (HAL_UART_Init(&huart3) != HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_SetTxFifoThreshold(&huart3, UART_TXFIFO_THRESHOLD_1_8)
			!= HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_SetRxFifoThreshold(&huart3, UART_RXFIFO_THRESHOLD_1_8)
			!= HAL_OK) {
		Error_Handler();
	}
	if (HAL_UARTEx_DisableFifoMode(&huart3) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN USART3_Init 2 */

	/* USER CODE END USART3_Init 2 */

}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	/* USER CODE BEGIN MX_GPIO_Init_1 */
	/* USER CODE END MX_GPIO_Init_1 */

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(LCD_A0_GPIO_Port, LCD_A0_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOA, LCD_CS_Pin | LCD_RST_Pin | USART1_DE_Pin,
			GPIO_PIN_RESET);

	/*Configure GPIO pin : PC14 */
	GPIO_InitStruct.Pin = GPIO_PIN_14;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	/*Configure GPIO pin : LCD_A0_Pin */
	GPIO_InitStruct.Pin = LCD_A0_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LCD_A0_GPIO_Port, &GPIO_InitStruct);

	/*Configure GPIO pins : LCD_CS_Pin USART1_DE_Pin */
	GPIO_InitStruct.Pin = LCD_CS_Pin | USART1_DE_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pin : LCD_RST_Pin */
	GPIO_InitStruct.Pin = LCD_RST_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LCD_RST_GPIO_Port, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_Init_2 */
	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

static void MX_SPI2_DeInit(void) {
	/* USER CODE BEGIN SPI2_DeInit 0 */

	/* USER CODE END SPI2_DeInit 0 */

	if (HAL_SPI_DeInit(&hspi2) != HAL_OK) {
		Error_Handler();
	}

	/* USER CODE BEGIN SPI2_DeInit 1 */
	/* Tambahkan jika ada pin yang perlu di-reset manual */
	/* USER CODE END SPI2_DeInit 1 */
}

static void MX_USART1_UART_DeInit(void) {
	/* USER CODE BEGIN USART1_DeInit 0 */

	/* USER CODE END USART1_DeInit 0 */

	if (HAL_UART_DeInit(&huart1) != HAL_OK) {
		Error_Handler();
	}

	/* USER CODE BEGIN USART1_DeInit 1 */

	/* USER CODE END USART1_DeInit 1 */
}

static void MX_USART3_UART_DeInit(void) {
	/* USER CODE BEGIN USART3_DeInit 0 */

	/* USER CODE END USART3_DeInit 0 */

	if (HAL_UART_DeInit(&huart3) != HAL_OK) {
		Error_Handler();
	}

	/* USER CODE BEGIN USART3_DeInit 1 */

	/* USER CODE END USART3_DeInit 1 */
}

static void MX_GPIO_DeInit(void) {
	/* USER CODE BEGIN MX_GPIO_DeInit 0 */

	/* USER CODE END MX_GPIO_DeInit 0 */

	/* Reset semua pin yang diinisialisasi di bootloader ke default (Analog / Input Floating) */

	/* GPIO Ports Clock Enable dulu (agar bisa diubah) */
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/* Reset pin-pin yang digunakan */
	HAL_GPIO_DeInit(LCD_A0_GPIO_Port, LCD_A0_Pin);
	HAL_GPIO_DeInit(GPIOA, LCD_CS_Pin | LCD_RST_Pin | USART1_DE_Pin);
	HAL_GPIO_DeInit(GPIOC, GPIO_PIN_14);        // pin input yang ada
	HAL_GPIO_DeInit(LCD_RST_GPIO_Port, LCD_RST_Pin);

	/* Optional: Reset seluruh GPIO ke Analog (recommended di bootloader) */
	/* Ini membuat pin tidak mengganggu main firmware */
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };

	GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = GPIO_NOPULL;

	/* Reset semua pin di port yang dipakai */
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_DeInit 1 */

	/* USER CODE END MX_GPIO_DeInit 1 */
}

uint8_t GPIO_ReadDebounced(GPIO_TypeDef *p_pGpioPort, uint16_t pin,
		uint32_t delay_count) {
	uint8_t stable;

	/* baca awal */
	stable = (HAL_GPIO_ReadPin(p_pGpioPort, pin) == GPIO_PIN_SET) ? 1U : 0U;

	/* debounce delay (ms) */
	HAL_Delay(delay_count);

	/* baca ulang */
	uint8_t sample =
			(HAL_GPIO_ReadPin(p_pGpioPort, pin) == GPIO_PIN_SET) ? 1U : 0U;

	/* jika tetap sama → valid, jika berubah → 0 */
	return (sample == stable) ? stable : 0U;
}

static void JumpToFirmware(uint32_t address) {
	typedef void (*pFunction)(void);

	uint32_t msp_value;
	uint32_t reset_handler_addr;
	pFunction jump_to_app;

	/*
	 if (IsValidFirmwareAddress(address) == 0)
	 {
	 return;
	 }
	 */
	msp_value = *(volatile uint32_t*) address;
	reset_handler_addr = *(volatile uint32_t*) (address + 4U);

	__disable_irq();

	/* Matikan SysTick dan bersihkan pending exception */
	SysTick->CTRL = 0U;
	SysTick->LOAD = 0U;
	SysTick->VAL = 0U;
	SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

	/* Disable + clear semua NVIC pending interrupt */
	for (uint32_t i = 0U; i < 8U; i++) {
		NVIC->ICER[i] = 0xFFFFFFFFU;
		NVIC->ICPR[i] = 0xFFFFFFFFU;
	}

	/* Deinit GPIO yang mungkin dipakai app lama */
	//DeInit_AllGPIO_L4Q5();
	/* Reset clock tree ke default state */
	HAL_RCC_DeInit();

	/* Set vector table ke firmware tujuan */
	SCB->VTOR = address;
	__DSB();
	__ISB();

	/* Reset context thread */
	__set_CONTROL(0U);
	__set_PSP(0U);
	__set_BASEPRI(0U);
	__set_FAULTMASK(0U);

	/* Set MSP aplikasi */
	__set_MSP(msp_value);
	__DSB();
	__ISB();

	/* Lompat ke Reset_Handler aplikasi */
	jump_to_app = (pFunction) reset_handler_addr;
	jump_to_app();

	while (1) {
		__NOP();
	}
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartTaskSupervisor */
/**
 * @brief  Function implementing the TaskSupervisor thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskSupervisor */
void StartTaskSupervisor(void *argument) {
	/* USER CODE BEGIN 5 */
	uint32_t counterTaskHeartbeat = 0;
	/* Infinite loop */
	for (;;) {
		//additional 2026 untuk management HAL_IWDG_Refresh(&hiwdg);
		counterTaskHeartbeat = counterTaskHeartbeat + 1U;
		if (counterTaskHeartbeat >= 20U) {
			counterTaskHeartbeat = 0U;
			if (taskHeartbeat[TASK_MODBUS] != lastHeartbeat[TASK_MODBUS]) {
				HAL_IWDG_Refresh(&hiwdg);
			} else {
				/* no action by MISRA C*/
			}
		} else if (counterTaskHeartbeat == 15U) {
			lastHeartbeat[TASK_MODBUS] = taskHeartbeat[TASK_MODBUS];
		} else {
			/* no action by MISRA C*/
		}
		osDelay(1000);
	}
	/* USER CODE END 5 */
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
	/* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
