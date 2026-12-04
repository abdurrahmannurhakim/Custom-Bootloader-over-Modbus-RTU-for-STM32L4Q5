################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Modules/gui/u8g2/csrc/u8g2_bitmap.c \
../Core/Modules/gui/u8g2/csrc/u8g2_box.c \
../Core/Modules/gui/u8g2/csrc/u8g2_buffer.c \
../Core/Modules/gui/u8g2/csrc/u8g2_circle.c \
../Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.c \
../Core/Modules/gui/u8g2/csrc/u8g2_d_memory.c \
../Core/Modules/gui/u8g2/csrc/u8g2_d_setup.c \
../Core/Modules/gui/u8g2/csrc/u8g2_font.c \
../Core/Modules/gui/u8g2/csrc/u8g2_fonts.c \
../Core/Modules/gui/u8g2/csrc/u8g2_hvline.c \
../Core/Modules/gui/u8g2/csrc/u8g2_input_value.c \
../Core/Modules/gui/u8g2/csrc/u8g2_intersection.c \
../Core/Modules/gui/u8g2/csrc/u8g2_kerning.c \
../Core/Modules/gui/u8g2/csrc/u8g2_line.c \
../Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.c \
../Core/Modules/gui/u8g2/csrc/u8g2_message.c \
../Core/Modules/gui/u8g2/csrc/u8g2_polygon.c \
../Core/Modules/gui/u8g2/csrc/u8g2_selection_list.c \
../Core/Modules/gui/u8g2/csrc/u8g2_setup.c \
../Core/Modules/gui/u8g2/csrc/u8log.c \
../Core/Modules/gui/u8g2/csrc/u8log_u8g2.c \
../Core/Modules/gui/u8g2/csrc/u8log_u8x8.c \
../Core/Modules/gui/u8g2/csrc/u8x8_8x8.c \
../Core/Modules/gui/u8g2/csrc/u8x8_byte.c \
../Core/Modules/gui/u8g2/csrc/u8x8_cad.c \
../Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.c \
../Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.c \
../Core/Modules/gui/u8g2/csrc/u8x8_debounce.c \
../Core/Modules/gui/u8g2/csrc/u8x8_display.c \
../Core/Modules/gui/u8g2/csrc/u8x8_fonts.c \
../Core/Modules/gui/u8g2/csrc/u8x8_gpio.c \
../Core/Modules/gui/u8g2/csrc/u8x8_input_value.c \
../Core/Modules/gui/u8g2/csrc/u8x8_message.c \
../Core/Modules/gui/u8g2/csrc/u8x8_selection_list.c \
../Core/Modules/gui/u8g2/csrc/u8x8_setup.c \
../Core/Modules/gui/u8g2/csrc/u8x8_string.c \
../Core/Modules/gui/u8g2/csrc/u8x8_u16toa.c \
../Core/Modules/gui/u8g2/csrc/u8x8_u8toa.c 

OBJS += \
./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.o \
./Core/Modules/gui/u8g2/csrc/u8g2_box.o \
./Core/Modules/gui/u8g2/csrc/u8g2_buffer.o \
./Core/Modules/gui/u8g2/csrc/u8g2_circle.o \
./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.o \
./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.o \
./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.o \
./Core/Modules/gui/u8g2/csrc/u8g2_font.o \
./Core/Modules/gui/u8g2/csrc/u8g2_fonts.o \
./Core/Modules/gui/u8g2/csrc/u8g2_hvline.o \
./Core/Modules/gui/u8g2/csrc/u8g2_input_value.o \
./Core/Modules/gui/u8g2/csrc/u8g2_intersection.o \
./Core/Modules/gui/u8g2/csrc/u8g2_kerning.o \
./Core/Modules/gui/u8g2/csrc/u8g2_line.o \
./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.o \
./Core/Modules/gui/u8g2/csrc/u8g2_message.o \
./Core/Modules/gui/u8g2/csrc/u8g2_polygon.o \
./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.o \
./Core/Modules/gui/u8g2/csrc/u8g2_setup.o \
./Core/Modules/gui/u8g2/csrc/u8log.o \
./Core/Modules/gui/u8g2/csrc/u8log_u8g2.o \
./Core/Modules/gui/u8g2/csrc/u8log_u8x8.o \
./Core/Modules/gui/u8g2/csrc/u8x8_8x8.o \
./Core/Modules/gui/u8g2/csrc/u8x8_byte.o \
./Core/Modules/gui/u8g2/csrc/u8x8_cad.o \
./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.o \
./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.o \
./Core/Modules/gui/u8g2/csrc/u8x8_debounce.o \
./Core/Modules/gui/u8g2/csrc/u8x8_display.o \
./Core/Modules/gui/u8g2/csrc/u8x8_fonts.o \
./Core/Modules/gui/u8g2/csrc/u8x8_gpio.o \
./Core/Modules/gui/u8g2/csrc/u8x8_input_value.o \
./Core/Modules/gui/u8g2/csrc/u8x8_message.o \
./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.o \
./Core/Modules/gui/u8g2/csrc/u8x8_setup.o \
./Core/Modules/gui/u8g2/csrc/u8x8_string.o \
./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.o \
./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.o 

C_DEPS += \
./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.d \
./Core/Modules/gui/u8g2/csrc/u8g2_box.d \
./Core/Modules/gui/u8g2/csrc/u8g2_buffer.d \
./Core/Modules/gui/u8g2/csrc/u8g2_circle.d \
./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.d \
./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.d \
./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.d \
./Core/Modules/gui/u8g2/csrc/u8g2_font.d \
./Core/Modules/gui/u8g2/csrc/u8g2_fonts.d \
./Core/Modules/gui/u8g2/csrc/u8g2_hvline.d \
./Core/Modules/gui/u8g2/csrc/u8g2_input_value.d \
./Core/Modules/gui/u8g2/csrc/u8g2_intersection.d \
./Core/Modules/gui/u8g2/csrc/u8g2_kerning.d \
./Core/Modules/gui/u8g2/csrc/u8g2_line.d \
./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.d \
./Core/Modules/gui/u8g2/csrc/u8g2_message.d \
./Core/Modules/gui/u8g2/csrc/u8g2_polygon.d \
./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.d \
./Core/Modules/gui/u8g2/csrc/u8g2_setup.d \
./Core/Modules/gui/u8g2/csrc/u8log.d \
./Core/Modules/gui/u8g2/csrc/u8log_u8g2.d \
./Core/Modules/gui/u8g2/csrc/u8log_u8x8.d \
./Core/Modules/gui/u8g2/csrc/u8x8_8x8.d \
./Core/Modules/gui/u8g2/csrc/u8x8_byte.d \
./Core/Modules/gui/u8g2/csrc/u8x8_cad.d \
./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.d \
./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.d \
./Core/Modules/gui/u8g2/csrc/u8x8_debounce.d \
./Core/Modules/gui/u8g2/csrc/u8x8_display.d \
./Core/Modules/gui/u8g2/csrc/u8x8_fonts.d \
./Core/Modules/gui/u8g2/csrc/u8x8_gpio.d \
./Core/Modules/gui/u8g2/csrc/u8x8_input_value.d \
./Core/Modules/gui/u8g2/csrc/u8x8_message.d \
./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.d \
./Core/Modules/gui/u8g2/csrc/u8x8_setup.d \
./Core/Modules/gui/u8g2/csrc/u8x8_string.d \
./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.d \
./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Modules/gui/u8g2/csrc/%.o Core/Modules/gui/u8g2/csrc/%.su Core/Modules/gui/u8g2/csrc/%.cyclo: ../Core/Modules/gui/u8g2/csrc/%.c Core/Modules/gui/u8g2/csrc/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L4Q5xx -c -I../Core/Inc -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules" -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/gui" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Apps" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/Internal Memory" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Modules-2f-gui-2f-u8g2-2f-csrc

clean-Core-2f-Modules-2f-gui-2f-u8g2-2f-csrc:
	-$(RM) ./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.d ./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.o ./Core/Modules/gui/u8g2/csrc/u8g2_bitmap.su ./Core/Modules/gui/u8g2/csrc/u8g2_box.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_box.d ./Core/Modules/gui/u8g2/csrc/u8g2_box.o ./Core/Modules/gui/u8g2/csrc/u8g2_box.su ./Core/Modules/gui/u8g2/csrc/u8g2_buffer.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_buffer.d ./Core/Modules/gui/u8g2/csrc/u8g2_buffer.o ./Core/Modules/gui/u8g2/csrc/u8g2_buffer.su ./Core/Modules/gui/u8g2/csrc/u8g2_circle.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_circle.d ./Core/Modules/gui/u8g2/csrc/u8g2_circle.o ./Core/Modules/gui/u8g2/csrc/u8g2_circle.su ./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.d ./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.o ./Core/Modules/gui/u8g2/csrc/u8g2_cleardisplay.su ./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.d ./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.o ./Core/Modules/gui/u8g2/csrc/u8g2_d_memory.su ./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.d ./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.o ./Core/Modules/gui/u8g2/csrc/u8g2_d_setup.su ./Core/Modules/gui/u8g2/csrc/u8g2_font.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_font.d ./Core/Modules/gui/u8g2/csrc/u8g2_font.o ./Core/Modules/gui/u8g2/csrc/u8g2_font.su ./Core/Modules/gui/u8g2/csrc/u8g2_fonts.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_fonts.d ./Core/Modules/gui/u8g2/csrc/u8g2_fonts.o ./Core/Modules/gui/u8g2/csrc/u8g2_fonts.su ./Core/Modules/gui/u8g2/csrc/u8g2_hvline.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_hvline.d ./Core/Modules/gui/u8g2/csrc/u8g2_hvline.o ./Core/Modules/gui/u8g2/csrc/u8g2_hvline.su ./Core/Modules/gui/u8g2/csrc/u8g2_input_value.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_input_value.d ./Core/Modules/gui/u8g2/csrc/u8g2_input_value.o ./Core/Modules/gui/u8g2/csrc/u8g2_input_value.su ./Core/Modules/gui/u8g2/csrc/u8g2_intersection.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_intersection.d ./Core/Modules/gui/u8g2/csrc/u8g2_intersection.o ./Core/Modules/gui/u8g2/csrc/u8g2_intersection.su ./Core/Modules/gui/u8g2/csrc/u8g2_kerning.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_kerning.d ./Core/Modules/gui/u8g2/csrc/u8g2_kerning.o ./Core/Modules/gui/u8g2/csrc/u8g2_kerning.su ./Core/Modules/gui/u8g2/csrc/u8g2_line.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_line.d ./Core/Modules/gui/u8g2/csrc/u8g2_line.o ./Core/Modules/gui/u8g2/csrc/u8g2_line.su ./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.d ./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.o ./Core/Modules/gui/u8g2/csrc/u8g2_ll_hvline.su ./Core/Modules/gui/u8g2/csrc/u8g2_message.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_message.d ./Core/Modules/gui/u8g2/csrc/u8g2_message.o ./Core/Modules/gui/u8g2/csrc/u8g2_message.su ./Core/Modules/gui/u8g2/csrc/u8g2_polygon.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_polygon.d ./Core/Modules/gui/u8g2/csrc/u8g2_polygon.o ./Core/Modules/gui/u8g2/csrc/u8g2_polygon.su ./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.d ./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.o ./Core/Modules/gui/u8g2/csrc/u8g2_selection_list.su ./Core/Modules/gui/u8g2/csrc/u8g2_setup.cyclo ./Core/Modules/gui/u8g2/csrc/u8g2_setup.d ./Core/Modules/gui/u8g2/csrc/u8g2_setup.o ./Core/Modules/gui/u8g2/csrc/u8g2_setup.su ./Core/Modules/gui/u8g2/csrc/u8log.cyclo ./Core/Modules/gui/u8g2/csrc/u8log.d ./Core/Modules/gui/u8g2/csrc/u8log.o ./Core/Modules/gui/u8g2/csrc/u8log.su ./Core/Modules/gui/u8g2/csrc/u8log_u8g2.cyclo ./Core/Modules/gui/u8g2/csrc/u8log_u8g2.d ./Core/Modules/gui/u8g2/csrc/u8log_u8g2.o ./Core/Modules/gui/u8g2/csrc/u8log_u8g2.su ./Core/Modules/gui/u8g2/csrc/u8log_u8x8.cyclo ./Core/Modules/gui/u8g2/csrc/u8log_u8x8.d ./Core/Modules/gui/u8g2/csrc/u8log_u8x8.o ./Core/Modules/gui/u8g2/csrc/u8log_u8x8.su ./Core/Modules/gui/u8g2/csrc/u8x8_8x8.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_8x8.d ./Core/Modules/gui/u8g2/csrc/u8x8_8x8.o ./Core/Modules/gui/u8g2/csrc/u8x8_8x8.su ./Core/Modules/gui/u8g2/csrc/u8x8_byte.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_byte.d ./Core/Modules/gui/u8g2/csrc/u8x8_byte.o ./Core/Modules/gui/u8g2/csrc/u8x8_byte.su ./Core/Modules/gui/u8g2/csrc/u8x8_cad.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_cad.d ./Core/Modules/gui/u8g2/csrc/u8x8_cad.o ./Core/Modules/gui/u8g2/csrc/u8x8_cad.su ./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.d ./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.o ./Core/Modules/gui/u8g2/csrc/u8x8_d_st7565.su ./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.d ./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.o ./Core/Modules/gui/u8g2/csrc/u8x8_d_stdio.su ./Core/Modules/gui/u8g2/csrc/u8x8_debounce.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_debounce.d ./Core/Modules/gui/u8g2/csrc/u8x8_debounce.o ./Core/Modules/gui/u8g2/csrc/u8x8_debounce.su ./Core/Modules/gui/u8g2/csrc/u8x8_display.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_display.d ./Core/Modules/gui/u8g2/csrc/u8x8_display.o ./Core/Modules/gui/u8g2/csrc/u8x8_display.su ./Core/Modules/gui/u8g2/csrc/u8x8_fonts.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_fonts.d ./Core/Modules/gui/u8g2/csrc/u8x8_fonts.o ./Core/Modules/gui/u8g2/csrc/u8x8_fonts.su ./Core/Modules/gui/u8g2/csrc/u8x8_gpio.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_gpio.d ./Core/Modules/gui/u8g2/csrc/u8x8_gpio.o ./Core/Modules/gui/u8g2/csrc/u8x8_gpio.su ./Core/Modules/gui/u8g2/csrc/u8x8_input_value.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_input_value.d ./Core/Modules/gui/u8g2/csrc/u8x8_input_value.o ./Core/Modules/gui/u8g2/csrc/u8x8_input_value.su ./Core/Modules/gui/u8g2/csrc/u8x8_message.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_message.d ./Core/Modules/gui/u8g2/csrc/u8x8_message.o ./Core/Modules/gui/u8g2/csrc/u8x8_message.su ./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.cyclo
	-$(RM) ./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.d ./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.o ./Core/Modules/gui/u8g2/csrc/u8x8_selection_list.su ./Core/Modules/gui/u8g2/csrc/u8x8_setup.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_setup.d ./Core/Modules/gui/u8g2/csrc/u8x8_setup.o ./Core/Modules/gui/u8g2/csrc/u8x8_setup.su ./Core/Modules/gui/u8g2/csrc/u8x8_string.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_string.d ./Core/Modules/gui/u8g2/csrc/u8x8_string.o ./Core/Modules/gui/u8g2/csrc/u8x8_string.su ./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.d ./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.o ./Core/Modules/gui/u8g2/csrc/u8x8_u16toa.su ./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.cyclo ./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.d ./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.o ./Core/Modules/gui/u8g2/csrc/u8x8_u8toa.su

.PHONY: clean-Core-2f-Modules-2f-gui-2f-u8g2-2f-csrc

