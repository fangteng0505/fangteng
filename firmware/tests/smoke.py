"""Run the actual Thumb binaries with small, synthetic register models.

No cycle accuracy, analog model, bus timing or real IRQ delivery. Timer/SysTick
handlers are called between emulation slices. Requires unicorn 2.1.4.
"""
from pathlib import Path
import struct
import unittest

from unicorn import (Uc, UC_ARCH_ARM, UC_MODE_MCLASS, UC_MODE_THUMB,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.arm_const import (UC_ARM_REG_SP, UC_ARM_REG_PC, UC_ARM_REG_LR,
                               UC_CPU_ARM_CORTEX_M4)

BUILD = Path(__file__).resolve().parents[1] / "build"
FLASH = 0x08000000
ADC = 0x50000000
UART = 0x40004400
TIM = 0x40000000
GPIO = 0x48000000


class Board:
    def __init__(self, name, adc_ok=True):
        image = (BUILD / (name + ".bin")).read_bytes()
        self.vectors = struct.unpack_from("<144I", image)
        self.rx, self.tx = bytearray(), bytearray()
        self.adc_ok = adc_ok
        self.raw = 2048
        self.led = False
        self.time = 0
        m = self.cpu = Uc(UC_ARCH_ARM, UC_MODE_MCLASS | UC_MODE_THUMB)
        m.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
        for addr, size in [(FLASH, 0x80000), (0x20000000, 0x14000),
                           (GPIO, 4096), (TIM, 0x22000), (ADC, 4096),
                           (0xe000e000, 4096)]:
            m.mem_map(addr, size)
        m.mem_write(FLASH, image)
        m.reg_write(UC_ARM_REG_SP, self.vectors[0])
        m.hook_add(UC_HOOK_MEM_READ, self.read, begin=UART, end=UART + 0x28)
        m.hook_add(UC_HOOK_MEM_WRITE, self.write, begin=TIM, end=ADC + 0x40)
        m.emu_start(self.vectors[1], 0, count=3000)

    def put(self, addr, value):
        self.cpu.mem_write(addr, struct.pack("<I", value))

    def get(self, addr):
        return struct.unpack("<I", self.cpu.mem_read(addr, 4))[0]

    def read(self, cpu, access, addr, size, value, user):
        if addr == UART + 0x1c:
            self.put(addr, 128 | (32 if self.rx else 0))
        elif addr == UART + 0x24 and self.rx:
            self.put(addr, self.rx.pop(0))

    def write(self, cpu, access, addr, size, value, user):
        if addr == GPIO + 0x18:
            self.led = bool(value & 32)
        elif addr == UART + 0x28:
            self.tx.append(value & 255)
        elif addr == TIM + 0x14 and value == 1:
            self.put(TIM + 0x10, 1)
        elif addr == ADC + 8 and self.adc_ok:
            if value & 4:
                self.put(ADC + 0x40, self.raw)
                self.put(ADC, 5)
            elif value & 1:
                self.put(ADC, 1)

    def irq(self, index):
        m = self.cpu
        saved = m.context_save()
        sentinel = FLASH + 0x70000
        m.reg_write(UC_ARM_REG_LR, sentinel | 1)
        m.emu_start(self.vectors[index], sentinel, count=100)
        if m.reg_read(UC_ARM_REG_PC) != sentinel:
            raise RuntimeError("handler did not return")
        m.context_restore(saved)

    def step(self, milliseconds):
        m = self.cpu
        for _ in range(milliseconds):
            self.time += 1
            if self.get(0xe000e010) == 7:
                self.irq(15)
            if self.time % 100 == 0 and self.get(TIM + 0x0c) & 1:
                self.irq(44)
            if self.adc_ok:
                self.put(ADC + 8, self.get(ADC + 8) & ~0x80000004)
            m.emu_start(m.reg_read(UC_ARM_REG_PC) | 1, 0, count=2500)


class Smoke(unittest.TestCase):
    def test_blink(self):
        b = Board("01_blink")
        b.step(499)
        self.assertFalse(b.led)
        b.step(1)
        self.assertTrue(b.led)
        b.step(500)
        self.assertFalse(b.led)

    def test_button(self):
        b = Board("02_button")
        b.put(GPIO + 0x810, 1 << 13)
        b.step(20)
        self.assertFalse(b.led)
        b.step(40)
        self.assertTrue(b.led)

    def test_serial(self):
        b = Board("03_serial")
        b.rx.extend(b"1?0")
        b.step(4)
        self.assertTrue(b.tx.endswith(b"LED=1\r\nLED=1\r\nLED=0\r\n"))
        self.assertFalse(b.led)

    def test_irq(self):
        b = Board("04_timer_irq")
        self.assertEqual(b.get(TIM + 0x28), 1599)
        self.assertEqual(b.get(TIM + 0x2c), 999)
        self.assertEqual(b.get(0xe000e100), 1 << 28)
        b.step(1000)
        self.assertIn(b"ticks=10\r\n", b.tx)

    def test_pwm(self):
        b = Board("05_pwm")
        b.step(1000)
        self.assertEqual(b.get(TIM + 0x34), 1000)
        b.step(500)
        self.assertEqual(b.get(TIM + 0x34), 500)

    def test_adc(self):
        b = Board("06_adc")
        b.step(101)
        self.assertIn(b"100,2048,1650\r\n", b.tx)

    def test_fault(self):
        b = Board("06_adc", adc_ok=False)
        b.step(20)
        self.assertIn(b"ERR ADC init", b.tx)

    def test_filter(self):
        b = Board("07_filter")
        b.raw = 4095
        b.step(101)
        self.assertTrue(b.led)
        b.raw = 2048
        b.step(100)
        self.assertTrue(b.led)
        b.raw = 0
        b.step(100)
        self.assertFalse(b.led)

    def test_hold(self):
        b = Board("08_dimmer")
        b.step(51)
        self.assertEqual(b.get(TIM + 0x34), 500)
        b.put(GPIO + 0x810, 1 << 13)
        b.raw = 4095
        b.step(51)
        self.assertEqual(b.get(TIM + 0x34), 500)
        self.assertIn(b"100,4095,3300", b.tx)


if __name__ == "__main__":
    unittest.main()
