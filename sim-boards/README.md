# sim-boards: zerolag-ui on simulated boards

Real compilers, simulated chips, so the numbers do not wait for hardware.

| Folder | Board | Simulator | What is exact |
|---|---|---|---|
| `uno/` | Arduino Uno (ATmega328P 16 MHz) + SSD1306 OLED on I2C | simavr | flash and RAM (avr-gcc), CPU time (every cycle); the I2C bus time is added from the bytes sent |

```sh
sudo apt install gcc-avr avr-libc simavr libsimavr-dev libelf-dev zlib1g-dev
make -C sim-boards/uno && sim-boards/uno/uno-sim build/uno-sim.png
```

The simulator programs only link the simulators' own libraries from your system; no simulator code is copied into this repo.
