# NUCLEO-G474RE · 实验手册

目标为 MB1367 上的 STM32G474RET6。程序直接从复位状态使用 HSI16，AHB、APB 均不分频。启动代码、链接脚本和驱动均在本目录。其他 G4 型号需要重新核对地址、向量编号、Flash 和 SRAM。

## 1. 构建与烧录

在仓库根目录执行 `python firmware/build.py`。默认用 Zig 0.13.0 的 C 编译器和 objcopy。Windows 第一次构建主机测试时可能要等待编译运行库。只跑 C 测试用 `--test-only`。另提供 `--gnu` 选项，需主机 cc、arm-none-eabi-gcc、arm-none-eabi-objcopy，当前本地验证使用 Zig。

1. 确认板型和跳线，先备份板上需要保留的程序。烧录会覆盖现有固件。
2. 用数据线连接 ST-LINK USB。在 STM32CubeProgrammer 选择 ST-LINK 和 SWD，连接目标板。
3. 选择 `firmware/build/01_blink.bin`，起始地址设为 `0x08000000`，启用写入后校验。写入后复位，在板载用户 LED 上应看到 1 秒一个完整周期。
4. 更换实验时选择对应编号的文件并重新复位。ELF 已包含地址。Keil 用户可把 BIN 交给 CubeProgrammer 烧录，也可以运行 `python firmware/keil/project.py` 生成 19 个独立的 µVision 5 工程，详见[工具链说明](../docs/toolchains.md)。

## 2. 板上资源

| 资源 | 配置 | 注意 |
| --- | --- | --- |
| 用户 LED | PA5，高电平亮 | 05、08 改用 AF1 TIM2_CH1，勿再用 GPIO 写 LED |
| B1 按键 | PC13，内部下拉，按下为高 | 默认连线，25 ms 软件消抖 |
| ST-LINK VCP | PA2 TX、PA3 RX，AF7 USART2，115200 8N1 | 使用连到 PA2/PA3 的 VCP 路由，非 PC4/PC5 |
| 电位器 | PA0 / A0 / ADC1_IN1 | 两端分别接本板 GND 和 3V3，滑动端接 A0 |
| 时间基准 | SysTick 1 ms | 依赖中断，勿在中断中调用阻塞式驱动 |

断电接线，先核对 3V3 和 GND。使用约 10 kΩ 电位器，保持输入在地与板上模拟参考范围内，不接 5 V。只测零点时可将 A0 接 GND。悬空输入不能用于判断精度。不同板卡修订版请核对 [ST UM2505](https://www.st.com/resource/en/user_manual/um2505-getting-started-with-stm32g4-series-nucleo64-board-stmicroelectronics.pdf) 的连接器与焊桥表。寄存器说明见 [STM32G474RE 技术文档](https://www.st.com/en/microcontrollers-microprocessors/stm32g474re.html#documentation) 中的 RM0440。

## 3. 观察与排查

- **01、02** — 观察 PA5。按住 B1 两秒只应翻转一次，完全松开后再按。若无反应，先运行 01 排除 LED 接线问题。
- **03、04** — 先打开 ST-LINK 的串口，再复位。03 发送 ASCII 字符 `1`、`?`、`0`，依次应收到 LED=1、LED=1、LED=0。04 每隔一秒报告 ticks=10、ticks=20 等。TIM2 的更新频率为 16 MHz / 1600 / 1000 = 10 Hz，ISR 只清标志并计数。若没有输出，核对端口、焊桥及是否被其他程序占用。
- **05** — TIM2 的时钟经 16 分频，计数周期 1000，PWM 为 1 kHz。CCR1 从 0 变为 1000 再返回。占空比线性变化，人眼感知的亮度不一定线性。
- **06** — ADC 以 HCLK/4 工作，启动后执行单端自校准。输出格式为 `ms,raw,mv`，例如 `100,2048,1650` 是理论示例。默认按 3300 mV 估算，换算为 round(raw × VREF_MV / 4095)。可用 `python firmware/build.py --vref-mv 3290` 传入自行测得的参考值，3290 仅为命令示例。
- **07** — 每 10 ms 采一次，每组 10 点去掉一个最大值和一个最小值，再求平均。报告的 raw 为滤波后的码值。上升到 1800 mV 点亮，下降到 1400 mV 熄灭，中间保持原状态。检查时可先从低向高，再反向旋转电位器。
- **08** — 每 50 ms 更新一次。B1 只锁定 PWM 输出，ADC 和串口仍在工作。锁定后旋转电位器，观察串口变化而灯光保持。再次按键恢复跟随。

若出现 `ERR ADC init`、`ERR ADC timeout` 或 `ERR TIM2 init` 并快闪，检查芯片型号和时钟配置后重新复位。示例采用轮询发送，适用于低速教学记录，未提供无损高速流保障。

## 4. 驱动移植

[lab.h](include/lab.h) 列出外设接口。每个例程只调用一次 board_init。TIM2 的中断模式和 PWM 模式互斥。[signal_tools.c](src/signal_tools.c) 仅依赖标准整数类型，可单独集成到其他工程。若在 CubeMX 工程中复用算法，请只加入 signal_tools.c 和对应头文件，避免重复定义启动向量、SysTick 和外设中断。

[模拟测试](tests/smoke.py) 运行默认 3300 mV 构建的二进制，按时间片主动调用中断处理函数，并提供简化的寄存器响应。更换参考电压后，应先恢复默认构建再跑这些固定期望值。测试不模拟实际中断仲裁、时钟误差或传感器噪声。
