# embedded-freertos-imu

FreeRTOS coursework snapshot for an EFM32 microcontroller and an LSM9DS1 IMU. Two tasks blink board LEDs. A third task talks to the accelerometer over I2C: it checks `WHO_AM_I`, enables the accelerometer, then polls the X-axis output.

This repository holds selected application and helper sources only. It is not a complete firmware project and it does not build on its own.

## What the code does

- `LedBlink` toggles LED 0 every 500 ms and LED 1 every 1000 ms.
- `ReadAccelerometre` initializes I2C at 8-bit address `0xD6`, reads `WHO_AM_I_XG`, and returns if the value is not `0x68`.
- On a matching identity it writes `0xA0` to `CTRL_REG6_XL` (476 Hz output data rate, ±2 g full scale).
- It then polls `STATUS_REG` (`STATUS_REG_0`, address `0x17`) and, while the accelerometer data-ready bit (`XLDA`, bit 0) is set, reads `OUT_X_H_XL` / `OUT_X_L_XL`, combines them into a signed 16-bit sample, prints `sample / 180`, and re-reads the status register.
- A queue of 10 integers is created. The accelerometer task sends one value at startup; later queue sends are commented out. No task receives from the queue.

## Tech used

- C, FreeRTOS tasks and queues
- Silicon Labs EFM32 peripheral headers (`em_chip.h`, `em_i2c.h`, `em_gpio.h`, `em_cmu.h`, and related BSP headers)
- I2C register access for the LSM9DS1 accelerometer/gyroscope
- Board support helpers for LEDs, I2C, and ITM `printf`

## Repository layout

```
coursework/EFM32_lsm9ds1/main.c                 Application tasks and startup
coursework/EFM32_lsm9ds1/src/bsp_i2c.c          I2C1 init and register read/write
coursework/EFM32_lsm9ds1/src/helper_functions.c `_write` redirect to ITM
coursework/EFM32_lsm9ds1/src/LSM9DS1_Registers.h
                                                LSM9DS1 register map (SparkFun)
coursework/EFM32_lsm9ds1/src/low_power_tick_management.c
                                                Silicon Labs / FreeRTOS tick and sleep hooks
```

## Dependencies

These are required to build and run the original lab, and they are not in this repository:

- A compatible Silicon Labs EFM32 board with the BSP LED and I2C pin mapping used by the sources (I2C1 on GPIO port C, pins 4 and 5)
- An LSM9DS1 connected on that I2C bus
- Silicon Labs Gecko SDK / emlib, board BSP (`bsp.h`, `bsp_trace.h`), startup code, and a linker script
- FreeRTOS and a matching `FreeRTOSConfig.h`
- The local header `bsp_i2c.h` (included by `main.c` and `bsp_i2c.c`, not present here)
- An ARM toolchain such as the one bundled with Simplicity Studio

`low_power_tick_management.c` also includes Silicon Labs sleep, RTC/BURTC, and RMU headers from the SDK.

## How to build and run

There is no Makefile, IDE project, or SDK tree in this repository, so the sources cannot be compiled here as a standalone application.

To run the original lab:

1. Create or open an EFM32 FreeRTOS project in Simplicity Studio (or an equivalent ARM GCC setup) that already provides the SDK, BSP, FreeRTOS, and `FreeRTOSConfig.h`.
2. Add the files under `coursework/EFM32_lsm9ds1/` and supply the missing `bsp_i2c.h` matching `bsp_i2c.c`.
3. Connect the LSM9DS1 and a debug console that can receive ITM `printf` output.
4. Build, flash, and confirm that `WHO_AM_I` prints as `104` (`0x68`) and that X-axis samples continue to print.

Hardware behavior has not been re-verified in this repository.

## Status

Unfinished as a redistributable project:

- SDK, FreeRTOS, BSP, startup files, `FreeRTOSConfig.h`, and `bsp_i2c.h` are omitted, so the snapshot is not independently buildable.
- Only the accelerometer X axis is read. Gyroscope, magnetometer, and the other accelerometer axes are unused.
- Sample conversion divides the raw X value by 180. The sources do not document the unit of that printed value.
- The queue is unused after the initial send.
- `I2C_Test()` in `bsp_i2c.c` is not called from `main`.
- No automated tests or CI are included.
- Application authorship of the coursework files is not fully documented in the sources. Third-party headers and helper files keep their original attribution.

## Attribution

- `LSM9DS1_Registers.h` comes from the SparkFun LSM9DS1 library (Jim Lindblom, beerware notice in the file).
- `bsp_i2c.c` and `helper_functions.c` carry the original author line from the lab helpers.
- `low_power_tick_management.c` is Silicon Labs / FreeRTOS tickless-idle code and retains those license headers.

No repository-wide license file is added, because the tree mixes coursework sources with third-party SparkFun, Silicon Labs, and FreeRTOS material.
