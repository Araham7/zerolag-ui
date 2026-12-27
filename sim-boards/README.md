# sim-boards: zerolag-ui on simulated boards

Real compilers, simulated chips, so the numbers do not wait for hardware.

| Folder | Board | Simulator | What is exact |
|---|---|---|---|
| `uno/` | Arduino Uno (ATmega328P 16 MHz) + SSD1306 OLED on I2C | simavr | flash and RAM (avr-gcc), CPU time (every cycle); the I2C bus time is added from the bytes sent |
| `cortex-m4/` | Cortex-M4 with FPU (the STM32F4 core), QEMU MPS2 AN386 board; zerolag-ui and LVGL 9.6.1 side by side | QEMU (`-icount 0`) | flash and RAM (arm-none-eabi-gcc), instructions executed; not the speed of a real chip |

```sh
sudo apt install gcc-avr avr-libc simavr libsimavr-dev libelf-dev zlib1g-dev gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm
make -C sim-boards/uno && sim-boards/uno/uno-sim build/uno-sim.png
sim-boards/cortex-m4/run.sh          # downloads LVGL to build it (never copied here)
```

The simulator programs only link the simulators' own libraries from your system; no simulator or LVGL code is copied into this repo. `cortex-m4/platform.c` (reset, UART, timer, exit for the AN386 board) is own code.
