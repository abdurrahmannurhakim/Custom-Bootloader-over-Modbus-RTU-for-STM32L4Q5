################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Modules/modbus/Modbus.c \
../Core/Modules/modbus/UARTCallback.c 

OBJS += \
./Core/Modules/modbus/Modbus.o \
./Core/Modules/modbus/UARTCallback.o 

C_DEPS += \
./Core/Modules/modbus/Modbus.d \
./Core/Modules/modbus/UARTCallback.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Modules/modbus/%.o Core/Modules/modbus/%.su Core/Modules/modbus/%.cyclo: ../Core/Modules/modbus/%.c Core/Modules/modbus/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L4Q5xx -c -I../Core/Inc -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules" -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/gui" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Apps" -I"D:/nitip c/Hakim Task/MVR STM32 2026/Firmware/AI Audit Bootloader/Core/Modules/Internal Memory" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Modules-2f-modbus

clean-Core-2f-Modules-2f-modbus:
	-$(RM) ./Core/Modules/modbus/Modbus.cyclo ./Core/Modules/modbus/Modbus.d ./Core/Modules/modbus/Modbus.o ./Core/Modules/modbus/Modbus.su ./Core/Modules/modbus/UARTCallback.cyclo ./Core/Modules/modbus/UARTCallback.d ./Core/Modules/modbus/UARTCallback.o ./Core/Modules/modbus/UARTCallback.su

.PHONY: clean-Core-2f-Modules-2f-modbus

