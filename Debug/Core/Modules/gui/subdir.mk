################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Modules/gui/gui.c 

OBJS += \
./Core/Modules/gui/gui.o 

C_DEPS += \
./Core/Modules/gui/gui.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Modules/gui/%.o Core/Modules/gui/%.su Core/Modules/gui/%.cyclo: ../Core/Modules/gui/%.c Core/Modules/gui/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L4Q5xx -c -I../Core/Inc -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules" -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/gui" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Apps" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/Internal Memory" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Modules-2f-gui

clean-Core-2f-Modules-2f-gui:
	-$(RM) ./Core/Modules/gui/gui.cyclo ./Core/Modules/gui/gui.d ./Core/Modules/gui/gui.o ./Core/Modules/gui/gui.su

.PHONY: clean-Core-2f-Modules-2f-gui

