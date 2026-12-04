# Custom Bootloader over Modbus RTU for STM32L4Q5

![MCU](https://img.shields.io/badge/MCU-STM32L4Q5-blue.svg)
![Core](https://img.shields.io/badge/Core-ARM%20Cortex--M4-lightgrey.svg)
![Protocol](https://img.shields.io/badge/Protocol-Modbus%20RTU-green.svg)

An STM32CubeIDE in-application programming (IAP) bootloader for the **STM32L4Q5CGTx**. It receives application binaries over Modbus RTU using USART1 and an RS-485 driver-enable pin, programs internal flash, and starts a valid application after reset. It uses STM32 HAL and FreeRTOS.

> **Security and test status:** This implementation does not authenticate the host or cryptographically verify firmware. Its fixed identification strings are not firmware signatures. The source has been built and tested with host-side HAL stubs, but the update, handoff, RDP activation, and recovery behavior have not been verified on hardware in the recorded audit. Test on your target before deployment.

**Explore:** [Boot flow](#system-architecture--boot-execution-flow) · [Flash layout](#flash-layout) · [Update protocol](#modbus-update-protocol) · [Application integration](#application-integration) · [Build and deployment](#build-and-deployment) · [Verification](#verification)

<details>
<summary><strong>Quick answers: connection, boot mode and application address</strong></summary>

| Question | Answer |
| --- | --- |
| How do I enter update mode? | Hold PC14 low during startup. |
| How do I connect? | Use USART1 with the board's RS-485 transceiver, slave ID 17, 38400 baud, 8N1. |
| Where does the application start? | `0x08020000`; maximum image size is 700 KiB. |
| Does startup change option bytes? | On RDP0, successful protection setup attempts to enable RDP1 and reload option bytes. |

</details>

## Features

- Modbus RTU slave update protocol with CRC checking and synchronous flash operation responses.
- Application bounds and vector validation; the first eight vector bytes are programmed last when an update completes.
- Flash writes in 64-bit doublewords, with final padding as needed and readback checks.
- PC14 boot selection and automatic RDP1 setup after the legacy firmware string has been checked or provisioned.
- Vector table relocation and application handoff. The application must service the already-running independent watchdog.

## System Architecture & Boot Execution Flow

```text
                         [ Power-on / Reset ]
                                  |
                                  v
                +----------------------------------+
                | Initialize hardware and watchdog |
                | Sample PC14                      |
                +----------------+-----------------+
                                 |
                                 v
                +----------------------------------+
                | Check or provision legacy string |
                +----------------+-----------------+
                                 |
                    Failed ------+------ Successful
                      |                    |
                      |                    v
                      |        +---------------------------+
                      |        | Check readout protection  |
                      |        +-------------+-------------+
                      |                      |
                      |          RDP0 -------+------- Already protected
                      |           |                        |
                      |           v                        |
                      |   +----------------------+         |
                      |   | Request RDP1 and     |         |
                      |   | reload option bytes  |         |
                      |   +----------+-----------+         |
                      |              |                     |
                      |       Reset -+-> [ Power-on / Reset ]
                      |              | Error               |
                      v              v                     v
              +--------------------------+   +----------------------------+
              | Enter Modbus bootloader  |<--| PC14 low or invalid app?   |
              | Wait for update requests |Yes+-------------+--------------+
              +-------------+------------+                 | No
                            |                              v
                            v               +------------------------------+
              +--------------------------+  | Deinitialize peripherals,    |
              | Erase application area   |  | set VTOR and jump to app     |
              | Receive firmware frames  |  +------------------------------+
              | Validate vectors & write |
              | first vector word last   |
              +-------------+------------+
                            |
                            v
                    [ Reply and reset ]
```

<details>
<summary><strong>How does the bootloader choose update mode?</strong></summary>

PC14 is sampled at startup with a pull-up and debounce. Holding it low selects the bootloader. A protection setup failure or invalid application vectors also prevents the application jump. Protection setup runs even when PC14 is held low.

</details>

<details>
<summary><strong>What happens to the legacy string and RDP?</strong></summary>

The legacy string is checked or provisioned before RDP setup. On RDP0, the bootloader requests RDP1 and reloads option bytes; a successful reload resets the device. Setup errors keep it in bootloader mode. The string is not a cryptographic verification of the application.

</details>

<details>
<summary><strong>What happens during the application jump?</strong></summary>

The bootloader checks the stack pointer and reset vector, deinitializes peripherals, relocates VTOR and transfers execution. The application must support the relocated vector table and service the already-running watchdog.

</details>

1. Initialize the hardware and watchdog, then sample PC14 with debounce. PC14 is configured with a pull-up; holding it low selects bootloader mode.
2. `SetupFirmwareProtection()` checks the legacy string at `0x080CFFF8`, writes it only if its full footprint is empty, and then checks readout protection. On RDP0, it requests RDP1 and reloads option bytes. A setup error prevents application startup.
3. If PC14 is high, setup succeeded, and the application vectors are valid, deinitialize the relevant peripherals and jump to `0x08020000`. Otherwise, start the Modbus bootloader.

The 64-character legacy string plus NUL uses a 72-byte flash programming footprint through `0x080D003F`. A conflicting or partially programmed footprint causes setup to fail; it is not erased automatically. This string is retained for compatibility with the application and is **not** an image integrity check. Separately, `FIRMWARE_UNIQUE_STRING` in `Core/Inc/main.h` is exposed as identification data in Modbus registers starting at 4800; the bootloader does not enforce a host handshake based on it.

## Flash layout

The updater supports the project's 1 MiB flash configuration with **DBANK enabled**, no bank swap, and 4 KiB pages. Other layouts are rejected for flash mutation.

| Region | Address range | Size / purpose |
| --- | --- | --- |
| Bootloader linker region | `0x08000000–0x0801DFFF` | 120 KiB |
| Gap | `0x0801E000–0x0801FFFF` | 8 KiB |
| Application | `0x08020000–0x080CEFFF` | 700 KiB; exclusive limit `0x080CF000` |
| Legacy string | `0x080CFFF8–0x080D003F` | 72-byte programming footprint, outside application area |

The application spans both banks. Page numbers used by the HAL are bank-relative; the updater handles the boundary at `0x08080000`. Do not change the partition by editing only the application linker script: the bootloader limits, erase behavior and reserved regions must remain consistent.

## Modbus update protocol

The active slave uses **ID 17**, **38400 baud, 8N1**, USART1 and the configured `USART1_DE` pin. The Modbus task waits 1500 ms before configuring and starting the slave; this is not a timed window that automatically launches the application. Addresses below are zero-based protocol register addresses. Use an RS-485 transceiver appropriate for the board and check pin assignments in the `.ioc` file.

```mermaid
flowchart TD
    A[Modbus bootloader ready] --> B[FC06: register 100 = 10012]
    B --> C[FC03 / FC04 read triggers application erase]
    C --> D{Erase successful?}
    D -- No --> X[Report error; restart update session]
    D -- Yes --> E[FC06: register 100 = 10013]
    E --> F[FC16: register 1000, image size and legacy wordSize]
    F --> G[FC16: register 2000, sequential image data]
    G --> H{All image bytes received?}
    H -- No --> G
    H -- Yes --> I[FC06: register 100 = 10014]
    I --> J{Valid vectors and flash writes successful?}
    J -- No --> X
    J -- Yes --> K[Write first vector doubleword last]
    K --> M{Write successful?}
    M -- No --> X
    M -- Yes --> N[Send response, then reset]
    N --> O[Run startup checks]
```

| Step | Request | Behavior |
| --- | --- | --- |
| 1 | FC06, register `100` = `10012` | Start a new update session. |
| 2 | FC03 or FC04 read | Triggers erasure of the entire application area. Wait for the response; register `500` then contains `10012`. Allow enough time for all 175 pages. |
| 3 | FC06, register `100` = `10013` | Mark the erased session ready. |
| 4 | FC16, start register `1000`, exactly 4 registers | Send image byte count as high word then low word, followed by legacy `wordSize` high and low words. The latter is accepted but not used. Image size must be 8–716800 bytes. |
| 5 | FC16, start register `2000`, 1–123 registers per request | Send image bytes in order: **low byte then high byte of each register value**. Wait for each response. Only the unused high byte of the final register may be extra when image length is odd. |
| 6 | FC06, register `100` = `10014` | Finish only after the exact byte count has arrived. The bootloader validates vectors, writes the final data and vector doubleword, replies, and resets. |

The Modbus CRC protects individual frames, not the complete image. There is no sequence number or packet offset, so a duplicated or reordered valid packet can corrupt the image. If a response is lost, abort and restart from step 1 rather than blindly retrying a data packet. There is no A/B image, rollback, whole-image checksum, cryptographic signing, or guarantee of recovery from power loss during flash operations.

The updater PC and main application are not included in this project; compatibility with a particular host must be verified, especially byte order, erase timeout, and the reply-before-reset behavior. For details and failure cases see [the audit report](audit/LAPORAN_AUDIT_STM32L4Q5.md).

<details>
<summary><strong>What should I do if an update response is lost?</strong></summary>

Stop the transfer and start a new session from command `10012`. Data packets have no sequence number or offset, so blindly retrying a packet could duplicate bytes in the image. Allow enough time for the full application erase before deciding that its response was lost.

</details>

<details>
<summary><strong>Does the update verify firmware authenticity?</strong></summary>

No. Modbus CRC checks each frame for transmission errors, and the bootloader checks the application vectors. Neither verifies the authenticity or integrity of the complete firmware image.

</details>

## Application integration

1. Link the application flash region at `0x08020000` with a maximum length of `700K`; its vector table must begin there. Do not place application contents in the reserved string area.
2. Configure application startup so `SCB->VTOR` points to `0x08020000` and remains correct when interrupts are enabled. Verify the generated `SystemInit` configuration; it can overwrite VTOR.
3. Refresh the independent watchdog in the application: it is started by the bootloader and cannot simply be stopped during handoff.
4. Generate a raw binary, for example:

   ```sh
   arm-none-eabi-objcopy -O binary application.elf application.bin
   ```

Check the resulting image size and vector table, then test the actual application handoff on the target.

## Build and deployment

1. Import the project into STM32CubeIDE using `STM32L4Q5CGTX_BOOTLOADER.ioc` and regenerate build files if required. The existing `Debug` output and makefiles may be stale or contain paths from another machine.
2. Review the actual settings in `Core/Apps/app_modbus.c`, `Core/Apps/app_modbus.h`, `Core/Inc/main.h`, and `Core/Modules/Internal Memory/internal_flash.h`. There is no `bootloader_config.h` or compile-time `AUTO_ENABLE_RDP1` switch in this project.
3. Build and verify the bootloader fits its linker region. Flash a freshly built image at `0x08000000` using ST-Link and STM32CubeProgrammer.
4. Before first execution, record option bytes and back up any required device data. **This source automatically attempts RDP1 on an RDP0 device after successful string setup**, including when PC14 selects bootloader mode. Plan production provisioning and debugger use accordingly.
5. Power-cycle as appropriate for the board and verify RDP status, update, boot, watchdog operation and recovery on the physical device.

RDP1 restricts debug access to protected flash; it does not provide authenticated updates. Regressing RDP1 to RDP0 can trigger a flash mass erase. Consult the STM32 reference manual and preserve required data before changing option bytes. RDP2 is irreversible and is not requested by this code.

<details>
<summary><strong>Where are the configuration settings?</strong></summary>

The Modbus slave ID and baud rate are set in `Core/Apps/app_modbus.c`; command values are in `Core/Apps/app_modbus.h`; the exposed identification string is in `Core/Inc/main.h`; and flash boundaries are in `Core/Modules/Internal Memory/internal_flash.h`. Review the linker script, erase layout, reserved regions, and application settings together before changing memory boundaries.

</details>

## Verification

The recorded audit reports builds at O0 and O2 and host tests using mocked HAL, including flash boundaries, protocol parsing and update state. These tests do not establish behavior on real hardware. Perform hardware tests for the actual updater, option-byte reload, application handoff, RS-485, watchdog, interrupted erase/program, and relevant device errata. See [audit/LAPORAN_AUDIT_STM32L4Q5.md](audit/LAPORAN_AUDIT_STM32L4Q5.md) for scope, reproduction and remaining risks.

## Author

**Abdurrahman Nurhakim**  
[Portfolio](https://abdurrahman-nurhakim.web.app/)

## License

No project-level license file was found in this checkout. Third-party components retain their own license files; confirm the project license before publishing or reusing it.
