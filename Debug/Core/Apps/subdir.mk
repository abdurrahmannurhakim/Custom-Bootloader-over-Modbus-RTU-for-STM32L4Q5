################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Apps/app_modbus.c 

OBJS += \
./Core/Apps/app_modbus.o 

C_DEPS += \
./Core/Apps/app_modbus.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Apps/%.o Core/Apps/%.su Core/Apps/%.cyclo: ../Core/Apps/%.c Core/Apps/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L4Q5xx -c -I../Core/Inc -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules" -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/gui" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Apps" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/Internal Memory" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Apps

clean-Core-2f-Apps:
	-$(RM) ./Core/Apps/app_modbus.cyclo ./Core/Apps/app_modbus.d ./Core/Apps/app_modbus.o ./Core/Apps/app_modbus.su

.PHONY: clean-Core-2f-Apps

