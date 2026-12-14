# Changelog

## v0.2.0-beta.1 · 2026-12-14

Software-tested preview for NUCLEO-G474RE. No physical-board validation yet.

- Added labs 09–20 covering EXTI, reaction time, capture, DMA8, SSD1306, CRC, keypad, PWM commands, PID simulation, peak hold, sleep and FreeRTOS queues.
- Added standalone Keil project generation for 01–19 and a CubeMX reference for the base pinout.
- Added a Python live monitor and MATLAB CSV analysis, with offline demo data.
- Added register-model tests and a packaging check for the flash images.
- Added a bilingual index, wiring diagram, bench checklist and contribution templates.

The preview ZIP includes 20 independent BIN images, a SHA256SUMS file and license notices. Flash only the selected NUCLEO-G474RE image at 0x08000000 after backing up the device. Use the source archive for the tools and examples.

## Initial source snapshot

Eight independent bare-metal examples, a CSV logger and an integer ADC calibration utility.
