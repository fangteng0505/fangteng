# Toolchains · 工具链

All commands run from the repository root. Keep the source tree writable and use an unmodified checkout for reproducible tests.

## Zig 0.13.0 + Python 3.9+

Install Zig from [ziglang.org](https://ziglang.org/download/) and put the executable on PATH. Alternatively set the ZIG environment variable to the full path. No Zig language code or Cube HAL is required.

```sh
python firmware/build.py --only 1
python firmware/build.py
python firmware/rtos/fetch.py
python firmware/build.py --rtos
python -m pip install unicorn==2.1.4
python firmware/tests/smoke.py -v
```

First command builds 01, second builds 01–19, fourth builds all 20. The simulator expects default 3300 mV images. Add `--vref-mv 3290` only when 3290 mV is your measured reference. The optional GNU path accepts `--gnu` and requires a host cc plus arm-none-eabi-gcc and objcopy. It has not been validated in this release.

## Keil µVision 5

```sh
python firmware/keil/project.py
```

安装 STM32G4xx_DFP 和 Arm Compiler 6。脚本按实验编号写入独立的 `.uvprojx`，每个工程只链接一个 main。用 µVision 打开 `firmware/keil/12_dma8.uvprojx`，选择 Rebuild。HEX、AXF 在 `firmware/build/mdk/12_dma8/`。只生成某一项可加 `--only 12`。重新生成会覆盖同名工程，请另存手工修改。构建日志与本机调试设置不入库。

实测构建组合为 MDK、ARMCLANG 6.7、Keil.STM32G4xx_DFP 1.5.0。工程采用独立的 scatter 文件和 Arm C 运行库启动入口。01–19 可选用 Keil，20 使用 Zig 路径。无需配置下载器即可构建。

## CubeMX

[G474Base.ioc](../firmware/cubemx/G474Base.ioc) is an independent pin and clock reference for the single-channel ADC setup. STM32CubeMX 6.18.1 loaded this file successfully. It is not the generator for the bare-metal examples.

在独立文件夹中打开副本，可查看 HSI16、ADC1_IN1、USART2、LD2 和 B1。使用 STM32Cube FW_G4 V1.6.3 生成自己的 HAL 工程时，请勿覆盖本仓库的启动文件。若复用滤波算法，只引入 signal_tools.c 与对应头文件。

## FreeRTOS

Lab 20 uses [FreeRTOS-Kernel V11.1.0](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0) under MIT. The fetch script validates the official ZIP digest before extracting a small subset into build/kernel. For offline installs use `python firmware/rtos/fetch.py --zip path/to/kernel.zip` with the GitHub source ZIP for that tag. Do not disable the digest check.

The ARM_CM3 GCC port runs the common integer-only instruction set on Cortex-M4 with soft float. Do not enable hardware floating point with this port. Use an FPU-aware port if adding FP instructions. The scheduler owns SysTick, SVC and PendSV. Its tick hook updates millis. Stacks and the four-slot queue use static allocation. The tiny freestanding memory routines and headers are isolated to the RTOS build. See [third-party notices](../NOTICE.md).
