param([ValidateSet('Original','Patched')][string]$Variant = 'Patched', [ValidateSet('O0','O2')][string]$Optimization = 'O0')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$gcc = 'C:/ST/STM32CubeIDE_1.13.2/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.11.3.rel1.win32_1.1.1.202309131626/tools/bin/arm-none-eabi-gcc.exe'
$bin = Split-Path $gcc
$out = Join-Path $PSScriptRoot "build-$Variant-$Optimization"
New-Item -ItemType Directory -Force $out | Out-Null
$include = @('Core/Inc','Core/Modules','Core/Modules/gui','Core/Modules/gui/u8g2/csrc','Core/Modules/modbus','Core/Modules/Internal Memory','Core/Apps','Drivers/STM32L4xx_HAL_Driver/Inc','Drivers/STM32L4xx_HAL_Driver/Inc/Legacy','Drivers/CMSIS/Device/ST/STM32L4xx/Include','Drivers/CMSIS/Include','Middlewares/Third_Party/FreeRTOS/Source/include','Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2','Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F')
$flags = @('-mcpu=cortex-m4','-mthumb','-mfpu=fpv4-sp-d16','-mfloat-abi=hard','-std=gnu11','-g3','-DDEBUG','-DUSE_HAL_DRIVER','-DSTM32L4Q5xx',"-$Optimization",'-ffunction-sections','-fdata-sections','-Wall','-Wextra','-Werror=implicit-function-declaration','-fstack-usage','--specs=nano.specs')
foreach ($dir in $include) {
    if ($Variant -eq 'Original' -and (Test-Path (Join-Path "$PSScriptRoot/original" $dir))) { $flags += '-I' + (Join-Path "$PSScriptRoot/original" $dir) }
    $flags += '-I' + (Join-Path $root $dir)
}
$objects = @()
$log = Join-Path $out 'build.log'
Set-Content $log ''
Push-Location $root
try {
    $sources = & rg --files Core Drivers Middlewares -g '*.c' -g '*.s'
    foreach ($source in $sources) {
        $inputFile = Join-Path $root $source
        if ($Variant -eq 'Original' -and (Test-Path (Join-Path "$PSScriptRoot/original" $source))) { $inputFile = Join-Path "$PSScriptRoot/original" $source }
        $object = Join-Path $out (($source -replace '[\\/ ]','_') + '.o')
        & $gcc @flags -c $inputFile -o $object 2>&1 | Out-File $log -Append
        if ($LASTEXITCODE -ne 0) { throw "Compile failed: $source; see $log" }
        $objects += $object
    }
    $rsp = Join-Path $out 'objects.rsp'
    $objects | ForEach-Object { '"' + ($_ -replace '\\','/') + '"' } | Set-Content $rsp
    & $gcc "@$rsp" -o "$out/bootloader.elf" -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard "-T$root/STM32L4Q5CGTX_FLASH.ld" --specs=nosys.specs --specs=nano.specs -static '-Wl,--gc-sections' "-Wl,-Map=$out/bootloader.map" '-Wl,--start-group' -lc -lm '-Wl,--end-group' 2>&1 | Out-File $log -Append
    if ($LASTEXITCODE -ne 0) { throw "Link failed: see $log" }
    & "$bin/arm-none-eabi-size.exe" "$out/bootloader.elf" | Tee-Object -FilePath "$out/size.txt"
    & "$bin/arm-none-eabi-objdump.exe" -d "$out/bootloader.elf" | Out-File "$out/disassembly.txt"
    Write-Output "Built $Variant $Optimization. No device was programmed."
} finally { Pop-Location }

