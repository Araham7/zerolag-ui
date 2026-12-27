# sim-boards: zerolag-ui on simulated boards

Real compilers, simulated chips, so the numbers do not wait for hardware.

| Folder | Board | Simulator | What is exact |
|---|---|---|---|
| `uno/` | Arduino Uno (ATmega328P 16 MHz) + SSD1306 OLED on I2C | simavr | flash and RAM (avr-gcc), CPU time (every cycle); the I2C bus time is added from the bytes sent |
| `esp32/` | ESP32 (ESP-IDF 5.4 app, one core); zerolag-ui and LVGL 9.6.1 side by side | Espressif's QEMU (`-icount 0`) | flash and RAM (`idf.py size`), instructions executed; not the speed of a real chip |
| `cortex-m4/` | Cortex-M4 with FPU (the STM32F4 core), QEMU MPS2 AN386 board; zerolag-ui and LVGL 9.6.1 side by side | QEMU (`-icount 0`) | flash and RAM (arm-none-eabi-gcc), instructions executed; not the speed of a real chip |

```sh
sudo apt install gcc-avr avr-libc simavr libsimavr-dev libelf-dev zlib1g-dev gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm
make -C sim-boards/uno && sim-boards/uno/uno-sim build/uno-sim.png
sim-boards/uno/uno-sim --panel build # tile, icon bar, PIN, tank and log
sim-boards/cortex-m4/run.sh          # downloads LVGL to build it (never copied here)
. ~/esp/esp-idf/export.sh && python $IDF_PATH/tools/idf_tools.py install qemu-xtensa
sim-boards/esp32/run.sh
```

The simulator programs only link the simulators' own libraries from your system; no simulator or LVGL code is copied into this repo. `cortex-m4/platform.c` (reset, UART, timer, exit for the AN386 board) and `esp32/main/board.c` are own code.

These simulators have no screen for the Cortex-M4 and ESP32 tests, so those give numbers only; the Uno test draws its OLED to a PNG.
