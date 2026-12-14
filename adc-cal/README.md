# ADC Cal · 毫伏校准

Fit a straight line to paired readings and export a portable C99 header. Python 3.9+, standard library only.

在仓库根目录运行下面的命令。示例 CSV 是特意构造的直线数据，用来复核算法。请用实际测量值另建文件，避免把示例系数用于硬件。

```sh
python adc-cal/calibrate.py adc-cal/synthetic.csv --residuals --header calibration.h
python -m unittest discover -s adc-cal
```

## 采样

1. 保持同一块板、参考电压和测量接线。先确认采样稳定，选择覆盖工作范围的多个不同电压点。
2. 每行填入同一时刻固件显示值和参考仪表值，单位为整数 mV。首行必须为 `measured_mv,reference_mv`。串口记录没有参考仪表值，需要自行配对。
3. 至少需要两个不同的显示值。建议留出若干点单独验证。若更换 VREF_MV、输入分压或硬件，应重新测量。
4. 查看每点误差，排查饱和、接线和录入错误。训练残差不能代表独立测试精度。工具不会自动丢弃离群点。

## 计算与集成

普通最小二乘拟合 `reference = a × measured + b`。有理数计算后把 a 乘 10⁶ 存为 gain_ppm，b 乘 1000 存为 offset_uv。单位增益为 1000000。输出按最近整数 mV 舍入，恰好半数向上，饱和到 0…65535。斜率非正、数据缺失、超范围或已有同名输出时程序会报错。

```c
#include "calibration.h"
uint16_t corrected = adc_correct_mv(measured);
```

生成的头文件采用 64 位整数中间值。某些裸机工具链需要链接编译器运行库以支持 64 位除法。本仓库的固件默认不依赖该头文件。合成示例应得到 gain_ppm=1010000、offset_uv=-4000，输入 1500 时输出 1511 mV。
