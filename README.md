# STM32G4 Labs

**Eight bare-metal C labs for NUCLEO-G474RE**, a serial data logger and an ADC calibration utility. Build from source without a vendor SDK. Each experiment boots independently.

[实验与接线](firmware/README.md) · [串口记录](serial-log/README.md) · [ADC 校准](adc-cal/README.md) · [MIT](LICENSE)

从板载 LED 开始，到用电位器调光并把样本记录为 CSV。前五个实验只需开发板和 USB 数据线。后面三个实验使用 PA0 模拟输入。两个 Python 工具都带有合成数据，没有板子也可以先试。

| 目录 | 功能 | 独立入口 |
| --- | --- | --- |
| [firmware](firmware/) | STM32G474RE 寄存器驱动、8 个实验、链接与启动代码 | `python firmware/build.py` |
| [serial-log](serial-log/) | 从串口或文本记录 CSV，识别计时回绕和异常帧 | `python serial-log/logger.py --help` |
| [adc-cal](adc-cal/) | 多点线性拟合、误差报告、生成 C 头文件 | `python adc-cal/calibrate.py --help` |

## Quick start

Use Python 3.9+ and [Zig 0.13.0](https://ziglang.org/download/). Put `zig` on PATH or set `ZIG` to its absolute executable path. Run commands from the repository root. On Linux, replace `python` with `python3` where needed.

```sh
python firmware/build.py
python -m unittest discover -s serial-log
python -m unittest discover -s adc-cal
```

The build runs the C tests, then creates eight ELF/BIN pairs under `firmware/build/`. Each BIN starts at **0x08000000**. Choose one image at a time. Save existing firmware before flashing. See the [board guide](firmware/README.md) for pins, expected results and alternate toolchains.

## 实验索引

| 编号 | 源码 | 可观察现象 |
| --- | --- | --- |
| 01 | [GPIO 闪灯](firmware/examples/01_blink.c) | 每 500 ms 翻转一次 |
| 02 | [按键消抖](firmware/examples/02_button.c) | 按一次翻转一次，长按不重复 |
| 03 | [串口命令](firmware/examples/03_serial.c) | 发送 1、0、? 控制和查询 LED |
| 04 | [TIM2 中断](firmware/examples/04_timer_irq.c) | 每秒报告 10 个新增计数 |
| 05 | [PWM 呼吸灯](firmware/examples/05_pwm.c) | 1 kHz 载波，2 秒明暗周期 |
| 06 | [单通道采样](firmware/examples/06_adc.c) | 每 100 ms 输出一帧 |
| 07 | [滤波与迟滞](firmware/examples/07_filter.c) | 十次采样去极值，双阈值控制 LED |
| 08 | [电位器调光](firmware/examples/08_dimmer.c) | 按键锁定或恢复亮度，串口持续报告输入 |

## 无板试跑

```sh
python serial-log/logger.py --input serial-log/demo.txt --output capture-demo.csv
python adc-cal/calibrate.py adc-cal/synthetic.csv --residuals
```

这两份输入分别用于演示串口回放和仪表数据拟合。真实校准还要提供独立参考仪表的读数。

## Verification

- Build checks cover the stack pointer, ELF entry, Thumb reset vector, HardFault, SysTick and TIM2 vectors.
- Optional instruction-level tests use Unicorn with synthetic MMIO. After a default build, install `unicorn==2.1.4` and run `python firmware/tests/smoke.py -v`.
- **Hardware status** — no physical board measurements yet. Simulation cannot confirm electrical behavior, clock accuracy or serial routing.

欢迎提交可复现的问题。请附上板卡型号、实验编号、编译器版本、接线、预期现象和实际输出。请删去日志中的个人信息。
