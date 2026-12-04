#include "gui.h"
#include "main.h"

u8g2_t u8g2;
extern SPI_HandleTypeDef hspi2;



uint8_t u8x8_stm32_gpio_and_delay(U8X8_UNUSED u8x8_t *u8x8,
U8X8_UNUSED uint8_t msg, U8X8_UNUSED uint8_t arg_int,
U8X8_UNUSED void *arg_ptr) {
	switch (msg) {
	case U8X8_MSG_GPIO_AND_DELAY_INIT:
		HAL_GPIO_WritePin(LCD_A0_GPIO_Port, LCD_A0_Pin, GPIO_PIN_RESET);
		break;
	case U8X8_MSG_DELAY_MILLI:
		HAL_Delay(arg_int);
		break;
	case U8X8_MSG_GPIO_DC:
		HAL_GPIO_WritePin(LCD_A0_GPIO_Port, LCD_A0_Pin,
				(GPIO_PinState) arg_int);
		break;
	case U8X8_MSG_GPIO_RESET:
		HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin,
				(GPIO_PinState) arg_int);
		break;
	}
	return 1;
}

uint8_t u8x8_byte_4wire_hw_write_spi(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int,
		void *arg_ptr) {
	switch (msg) {
	case U8X8_MSG_BYTE_SEND:
		HAL_SPI_Transmit(&hspi2, (uint8_t*) arg_ptr, arg_int, 10000);
		break;
	case U8X8_MSG_BYTE_INIT:
		HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
		break;
	case U8X8_MSG_BYTE_SET_DC:
		HAL_GPIO_WritePin(LCD_A0_GPIO_Port, LCD_A0_Pin,
				(GPIO_PinState) arg_int);
		break;
	case U8X8_MSG_BYTE_START_TRANSFER:
		HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
		break;
	case U8X8_MSG_BYTE_END_TRANSFER:
		HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
		break;
	default:
		return 0;
	}
	return 1;
}

void GUIInit(void) {
	u8g2_Setup_st7565_64128n_f(&u8g2, U8G2_R0, u8x8_byte_4wire_hw_write_spi,
			u8x8_stm32_gpio_and_delay);
	u8g2_SetPowerSave(&u8g2, 1);
	u8g2_InitDisplay(&u8g2);
	u8g2_SetPowerSave(&u8g2, 0);
	u8g2_SetContrast(&u8g2, 90);
	u8g2_SetFont(&u8g2, u8g2_font_helvB08_tr);
	u8g2_ClearBuffer(&u8g2);
	u8g2_DrawXBM(&u8g2, 0, 10, 128, 32, logo_bitmap);
	u8g2_DrawUTF8(&u8g2, ALIGN_CENTER("@https://hexchiper.com"), 52,
			"@https://hexchiper.com");
	u8g2_SendBuffer(&u8g2);
	HAL_Delay(1000);
	u8g2_ClearBuffer(&u8g2);
	u8g2_SetFont(&u8g2, u8g2_font_HelvetiPixelOutline_tr);
	u8g2_DrawUTF8(&u8g2, ALIGN_CENTER("BOOT-TEST"), 15, "BOOT-TEST");
	u8g2_SendBuffer(&u8g2);
	u8g2_SetFont(&u8g2, u8g2_font_helvB08_tr);
	u8g2_DrawUTF8(&u8g2, ALIGN_CENTER("Bootloader Mode"), 30,
			"Bootloader Mode");
	u8g2_SendBuffer(&u8g2);
	u8g2_SetFont(&u8g2, u8g2_font_helvB08_tr);
	u8g2_DrawUTF8(&u8g2, ALIGN_CENTER("Slave ID : 17"), 52,
			"Slave ID: 17");
	u8g2_SendBuffer(&u8g2);
	u8g2_SetFont(&u8g2, u8g2_font_helvB08_tr);
	u8g2_DrawUTF8(&u8g2, ALIGN_CENTER("Baudrate : 38400"), 62,
			"Baudrate: 38400");
	u8g2_SendBuffer(&u8g2);
}

