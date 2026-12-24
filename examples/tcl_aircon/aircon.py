#!/usr/bin/env python3
"""
aircon.py: an air conditioner played on the computer (Linux, macOS), for the panel to speak to. It opens a serial port
of its own, a pseudo-terminal, prints its name, and answers there as an air conditioner does: a command sets it, a
question gets its status, the room grows cooler or warmer by 0.1 degree a second. Every command is printed. A word
typed here is its remote control: off, auto, cool, heat, dry or fan, or a temperature from 16 to 31.
"""
import os
import select
import sys
import time
import tty

# the codes of a mode and of a fan: in a command, in a status
MODES = {"auto": (8, 5), "cool": (3, 1), "heat": (1, 4), "dry": (2, 3), "fan": (7, 2)}
FANS = {0: 0x80, 1: 0x90, 6: 0xC0, 3: 0xA0, 7: 0xD0, 5: 0xB0}


def xor(data):
    total = 0
    for byte in data:
        total ^= byte
    return total


class AirConditioner:
    def __init__(self):
        self.on, self.mode, self.wanted, self.room = False, "auto", 24, 24.0
        self.fan, self.display, self.flags = 0, False, set()

    def live(self, seconds):
        aim = self.wanted if self.on and self.mode != "fan" else 24.0
        if self.on and (self.mode in ("cool", "dry") and aim > self.room or self.mode == "heat" and aim < self.room):
            return
        self.room += max(-0.1 * seconds, min(0.1 * seconds, aim - self.room))

    def command(self, p):
        self.on, self.display = bool(p[7] & 0x04), bool(p[7] & 0x40)
        if self.on:
            self.mode = next((name for name, codes in MODES.items() if codes[0] == p[8] & 0x0F), self.mode)
        self.wanted, self.fan = 31 - p[9], p[10] & 0x07
        bits = {"eco": p[7] & 0x80, "quiet": p[8] & 0x80, "turbo": p[8] & 0x40, "comfort": p[8] & 0x10, "sleep": p[19] & 1,
                "vertical": p[10] & 0x38, "horizontal": p[11] & 0x08}
        self.flags = {name for name, bit in bits.items() if bit}

    def status(self):
        """The status of 61 bytes; the room's temperature in 374ths of a degree Fahrenheit."""
        has = lambda name, bit: bit if name in self.flags else 0
        raw = round((self.room * 1.8 + 32) * 374)
        a = bytearray(60)
        a[0:5] = 0xBB, 1, 0, 4, 55
        a[7] = MODES[self.mode][1] | self.on * 0x10 | self.display * 0x20 | has("eco", 0x40) | has("turbo", 0x80)
        a[8] = self.wanted - 16 | FANS.get(self.fan, 0x80)
        a[9], a[10] = has("comfort", 4), has("vertical", 0x40) | has("horizontal", 0x20)
        a[17:19] = raw.to_bytes(2, "big")
        a[19], a[33] = has("sleep", 1), has("quiet", 0x80)
        return bytes(a) + bytes([xor(a)])

    def __str__(self):
        flags = ", ".join([f"fan {self.fan}"] + sorted(self.flags))
        return f"{self.mode if self.on else 'off'}, {self.wanted} °C, {flags}; the room {self.room:.1f} °C"


def packets(data):
    """The whole packets at the beginning of the bytes, which are taken out of them."""
    while len(data) > 4:
        size = data[4] + 6
        if data[0] != 0xBB or size > 64 or len(data) >= size and xor(data[:size]):
            del data[0]
        elif len(data) >= size:
            yield bytes(data[:size])
            del data[:size]
        else:
            return


def main():
    unit, data = AirConditioner(), bytearray()
    line, end = os.openpty()  # its other end is kept open, so that the panel may come and go
    tty.setraw(end)
    print(f"the air conditioner is at {os.ttyname(end)}", flush=True)
    last, inputs = time.monotonic(), [line, sys.stdin]
    while True:
        ready, _, _ = select.select(inputs, [], [], 0.5)
        now = time.monotonic()
        unit.live(now - last)
        last = now
        if line in ready:
            data += os.read(line, 256)
            for packet in packets(data):
                if packet[3] == 3 and len(packet) == 38:
                    unit.command(packet)
                    print("the panel:", unit, flush=True)
                elif packet[3] == 4:
                    os.write(line, unit.status())
        if sys.stdin in ready:
            typed = os.read(sys.stdin.fileno(), 256)
            if not typed:
                inputs.remove(sys.stdin)
            for word in typed.decode(errors="replace").lower().split():
                if word in MODES or word == "off":
                    unit.on, unit.mode = word != "off", word if word != "off" else unit.mode
                elif word.isdigit() and 16 <= int(word) <= 31:
                    unit.wanted = int(word)
                else:
                    continue
                print("the remote:", unit, flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
