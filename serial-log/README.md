# Serial Log · 串口采集与回放

[实时波形窗口和 CSV 导出](../docs/quickstart.md)支持单通道、八通道和 PID 格式。以下 logger.py 命令仅处理三列单通道帧。

Capture integer CSV telemetry, recover from broken lines and track time across a 32-bit millisecond rollover. Python 3.9+.

在仓库根目录运行。回放只依赖 Python 标准库，连接串口时才需要 pyserial。

```sh
python serial-log/logger.py --input serial-log/demo.txt --output capture-demo.csv
python -m pip install pyserial
python serial-log/logger.py --port COM5 --limit 300 --output capture.csv
```

把 COM5 换成设备管理器显示的端口，Linux 示例为 /dev/ttyACM0。波特率默认 115200，8N1。省略 `--limit` 后持续记录，按 Ctrl+C 结束并输出统计。输出文件必须是新路径。用 `--input -` 可从标准输入读取。

## 协议

每行 `ms,raw,mv`，均为无符号十进制整数，以 LF 或 CRLF 结尾。对应上电毫秒数、12 位 ADC 码、毫伏值。接受范围依次为 0…4294967295、0…4095、0…65535。空行和表头被忽略，损坏行计入 skipped。串口单行最多 128 字节，1 秒内未收完整会舍弃该行。

| 输出列 | 含义 |
| --- | --- |
| segment | 从 0 开始，推测发生重启或逆序时递增 |
| elapsed_ms | 当前段首个有效样本起的累计毫秒数 |
| ms, raw, mv | 三个原始字段 |

相邻时间戳之差按 2³² 取模，差值达到 2³¹ 时开始新段。间隔大于约 24.9 天、靠近回绕点的重启和乱序数据都可能影响判断。均值和总体标准差按所有有效帧在线计算，不随日志长度增加内存占用。

`demo.txt` 全为合成数据，包括一条说明、一条坏帧、一次回绕和一次重启。预期为 6 个有效样本、2 行跳过、均值 1650.00 mV。运行 `python -m unittest discover -s serial-log` 可复查解析和边界条件。
