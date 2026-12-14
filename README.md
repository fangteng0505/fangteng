![STM32G4 Labs · 20 experiments for NUCLEO-G474RE](docs/cover.svg)

# STM32G4 Labs

[![Build and test](https://github.com/fangteng0505/fangteng/actions/workflows/check.yml/badge.svg)](https://github.com/fangteng0505/fangteng/actions/workflows/check.yml)
[![MIT](https://img.shields.io/badge/license-MIT-04765e)](LICENSE)

**A hands-on lab kit for NUCLEO-G474RE.** Build 19 independent bare-metal C images and one FreeRTOS image. Explore GPIO, interrupts, DMA, OLED and control loops. Plot serial samples with Python or analyze an exported CSV in MATLAB.

**从第一次闪灯到八通道采集。** 前五个实验只用板载资源。没有开发板也能运行波形演示、校准工具和模拟测试。当前为软件验证预览版，尚无实机测量结果。

[下载预览版 / Releases](https://github.com/fangteng0505/fangteng/releases) · [中文指南](docs/quickstart.md) · [接线图](docs/wiring.svg) · [工具链](docs/toolchains.md) · [验证记录](docs/hardware.md) · [更新日志](CHANGELOG.md)

## Start in two minutes

**Without a board** — Run the eight-channel demo with Python 3.9+ and Tk. Freeze the display or export a new CSV file. The demo uses synthetic data.

```sh
python serial-log/scope.py
```

**With a board** — Install [Zig 0.13.0](https://ziglang.org/download/) and add it to PATH. From the repository root, build one lab and run the host checks.

```sh
python firmware/build.py --only 1
```

Back up the current firmware. Use STM32CubeProgrammer over ST-LINK/SWD to write `firmware/build/01_blink.bin` at `0x08000000` and verify it. Reset the board. LD2 should toggle every 500 ms. Never flash a BIN to a different board without checking its memory map. For Keil, run `python firmware/keil/project.py` and open a generated project.

## Choose a lab

| # | 示例源码 | Exercise |
| --- | --- | --- |
| 01 | [GPIO 闪灯](firmware/examples/01_blink.c) | One blink per second |
| 02 | [按键消抖](firmware/examples/02_button.c) | Toggle LD2 once per press |
| 03 | [串口命令](firmware/examples/03_serial.c) | Control the LED with 1, 0 and ? |
| 04 | [定时中断](firmware/examples/04_timer_irq.c) | Count interrupts at 10 Hz |
| 05 | [呼吸灯](firmware/examples/05_pwm.c) | 1 kHz PWM, 2 s fade |
| 06 | [电压采集](firmware/examples/06_adc.c) | Stream ADC codes and millivolts |
| 07 | [去极值与迟滞](firmware/examples/07_filter.c) | Reject outliers and avoid LED chatter |
| 08 | [电位器调光](firmware/examples/08_dimmer.c) | Freeze duty with B1 while sampling |
| 09 | [外部中断](firmware/examples/09_exti.c) | Count raw PC13 rising edges |
| 10 | [反应计时](firmware/examples/10_reaction.c) | Detect early presses and time a response |
| 11 | [输入捕获](firmware/examples/11_capture.c) | Measure a square wave on PA0 |
| 12 | [八通道 ADC + DMA](firmware/examples/12_dma8.c) | Transfer eight ranks per scan |
| 13 | [SSD1306 电压条](firmware/examples/13_oled.c) | Render a meter over software I²C |
| 14 | [串口校验](firmware/examples/14_crc.c) | Compute CRC-16/CCITT-FALSE |
| 15 | [竞赛练习 · 四键菜单](firmware/examples/15_menu.c) | Edit independent page values |
| 16 | [串口设置 PWM](firmware/examples/16_pwm_console.c) | Parse and validate duty commands |
| 17 | [PID 调速仿真](firmware/examples/17_pid_model.c) | Simulate a first-order motor model |
| 18 | [峰值保持](firmware/examples/18_peak_hold.c) | Track and reset a voltage peak |
| 19 | [休眠与按键唤醒](firmware/examples/19_sleep.c) | Pause SysTick and sleep until EXTI |
| 20 | [FreeRTOS 双任务](firmware/rtos/20_queue.c) | Pass ADC samples through a static queue |

[01–08 lab notes](firmware/README.md) · [09–20 lab notes](docs/experiments.md) · [Keil, CubeMX and FreeRTOS](docs/toolchains.md)

## Wire and record

![Logical wiring for a potentiometer and a 3.3 V SSD1306](docs/wiring.svg)

Turn off power before wiring. Use a 3.3 V module and appropriate pull-ups. Only the potentiometer is needed for lab 06. See [UM2505](https://www.st.com/resource/en/user_manual/um2505-getting-started-with-stm32g4-series-nucleo64-board-stmicroelectronics.pdf) for physical header locations.

```sh
python -m pip install pyserial==3.5
python serial-log/scope.py --port COM5
```

Replace COM5 with your ST-LINK virtual port. The scope recognizes single-channel ADC, DMA8 and PID rows. Close the scope before running the [command-line logger](serial-log/README.md) on the same port. For independent reference readings, try the [calibration utility](adc-cal/README.md). For offline plots, open [g4plot.m](matlab/g4plot.m) and run `g4plot()` from its directory.

## Reproduce the checks

```sh
python -m unittest discover -s serial-log
python -m unittest discover -s adc-cal
python -m pip install unicorn==2.1.4
python firmware/rtos/fetch.py
python firmware/build.py --rtos
python firmware/tests/smoke.py -v
```

The tests run C assertions, inspect flash vectors and execute Thumb code against a small register model. Lab 13 checks the missing-display path, 19 checks sleep setup, and 20 checks scheduler vectors only. Real ADC accuracy, wiring, interrupt timing, OLED operation and task scheduling still need [bench verification](docs/hardware.md).

Contributions with reproducible traces are welcome. Read [CONTRIBUTING](CONTRIBUTING.md) and [third-party notices](NOTICE.md). This independent project is released under the [MIT License](LICENSE).
