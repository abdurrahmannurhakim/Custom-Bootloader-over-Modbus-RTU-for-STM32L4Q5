################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/subdir.mk
-include Drivers/STM32L4xx_HAL_Driver/Src/subdir.mk
-include Core/Startup/subdir.mk
-include Core/Src/subdir.mk
-include Core/Modules/modbus/subdir.mk
-include Core/Modules/gui/u8g2/csrc/subdir.mk
-include Core/Modules/gui/subdir.mk
-include Core/Modules/Internal\ Memory/subdir.mk
-include Core/Apps/subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := STM32L4Q5CGTX_BOOTLOADER
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
EXECUTABLES += \
STM32L4Q5CGTX_BOOTLOADER.elf \

MAP_FILES += \
STM32L4Q5CGTX_BOOTLOADER.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
STM32L4Q5CGTX_BOOTLOADER.list \

OBJCOPY_HEX += \
STM32L4Q5CGTX_BOOTLOADER.hex \

OBJCOPY_BIN += \
STM32L4Q5CGTX_BOOTLOADER.bin \


# All Target
all: main-build

# Main-build Target
main-build: STM32L4Q5CGTX_BOOTLOADER.elf secondary-outputs

# Tool invocations
STM32L4Q5CGTX_BOOTLOADER.elf STM32L4Q5CGTX_BOOTLOADER.map: $(OBJS) $(USER_OBJS) D:\nitip\ c\Hakim\ Task\MVR\ STM32\ 2026\Firmware\AI\ Audit\ Bootloader\STM32L4Q5CGTX_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-gcc -o "STM32L4Q5CGTX_BOOTLOADER.elf" @"objects.list" $(USER_OBJS) $(LIBS) -mcpu=cortex-m4 -T"D:\nitip c\Hakim Task\MVR STM32 2026\Firmware\AI Audit Bootloader\STM32L4Q5CGTX_FLASH.ld" --specs=nosys.specs -Wl,-Map="STM32L4Q5CGTX_BOOTLOADER.map" -Wl,--gc-sections -static --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -Wl,--start-group -lc -lm -Wl,--end-group
	@echo 'Finished building target: $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo 'Finished building: $@'
	@echo ' '

STM32L4Q5CGTX_BOOTLOADER.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "STM32L4Q5CGTX_BOOTLOADER.list"
	@echo 'Finished building: $@'
	@echo ' '

STM32L4Q5CGTX_BOOTLOADER.hex: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O ihex $(EXECUTABLES) "STM32L4Q5CGTX_BOOTLOADER.hex"
	@echo 'Finished building: $@'
	@echo ' '

STM32L4Q5CGTX_BOOTLOADER.bin: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O binary $(EXECUTABLES) "STM32L4Q5CGTX_BOOTLOADER.bin"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) STM32L4Q5CGTX_BOOTLOADER.bin STM32L4Q5CGTX_BOOTLOADER.elf STM32L4Q5CGTX_BOOTLOADER.hex STM32L4Q5CGTX_BOOTLOADER.list STM32L4Q5CGTX_BOOTLOADER.map default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST) $(OBJCOPY_HEX) $(OBJCOPY_BIN)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
