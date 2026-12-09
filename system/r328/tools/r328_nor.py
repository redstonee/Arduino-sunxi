"""Capacity settings for the R328 three-byte-address SPI NOR path."""

import re

MIB = 1 << 20
CAPACITY = 8 * MIB
CAPACITIES = (MIB, 2 * MIB, 4 * MIB, CAPACITY, 16 * MIB)


def parse_flash_size(value):
    text = str(value).strip()
    units = re.fullmatch(r"([0-9]+)\s*Mi?B", text, re.IGNORECASE)
    try:
        size = int(units[1]) * MIB if units else int(text, 0)
    except ValueError:
        size = None
    if size not in CAPACITIES:
        raise ValueError(f"Invalid NOR flash size {value!r}; use 1MB, 2MB, 4MB, 8MB or 16MB")
    return size


def flash_model(size):
    return "W25Q80" if size == MIB else f"W25Q{size // MIB * 8}"
