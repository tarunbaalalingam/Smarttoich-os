#!/usr/bin/env python3
"""Read-only structural checks for Raspberry Pi SmartTouch OS images."""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

SECTOR = 512
FAT_TYPES = {0x0B, 0x0C}


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def partitions(mbr: bytes, image_size: int) -> list[dict]:
    if len(mbr) != SECTOR or mbr[510:512] != b"\x55\xaa":
        raise ValueError("invalid or missing MBR signature")
    result = []
    for index in range(4):
        offset = 446 + index * 16
        kind = mbr[offset + 4]
        start = u32(mbr, offset + 8)
        count = u32(mbr, offset + 12)
        if kind == 0 or count == 0:
            continue
        end = (start + count) * SECTOR
        if start == 0 or end > image_size:
            raise ValueError(f"partition {index + 1} extends outside the image")
        result.append({"number": index + 1, "type": kind, "start": start, "count": count})
    return result


def read_root_entries(stream, partition_start: int, partition_size: int) -> tuple[dict, list[dict]]:
    stream.seek(partition_start)
    boot = stream.read(SECTOR)
    bps = u16(boot, 11)
    spc = boot[13]
    reserved = u16(boot, 14)
    fat_count = boot[16]
    fat_size = u32(boot, 36)
    root_cluster = u32(boot, 44) & 0x0FFFFFFF
    if bps != SECTOR or not spc or not fat_count or not fat_size or root_cluster < 2:
        raise ValueError("invalid FAT32 BIOS parameter block")
    fat_bytes = fat_size * bps
    data_start = (reserved + fat_count * fat_size) * bps
    if data_start >= partition_size or data_start + (root_cluster - 2) * spc * bps >= partition_size:
        raise ValueError("FAT32 data area lies outside the boot partition")
    stream.seek(partition_start + reserved * bps)
    fat = stream.read(fat_bytes)
    if len(fat) != fat_bytes:
        raise ValueError("truncated FAT table")

    def clusters(first: int):
        current = first
        seen: set[int] = set()
        while 2 <= current < len(fat) // 4:
            if current in seen:
                raise ValueError("cycle in FAT cluster chain")
            seen.add(current)
            yield current
            nxt = u32(fat, current * 4) & 0x0FFFFFFF
            if nxt >= 0x0FFFFFF8:
                break
            if nxt == 0x0FFFFFF7 or nxt < 2:
                break
            current = nxt

    entries: list[dict] = []
    long_parts: dict[int, str] = {}
    for cluster in clusters(root_cluster):
        rel = data_start + (cluster - 2) * spc * bps
        if rel + spc * bps > partition_size:
            raise ValueError("root directory cluster lies outside the boot partition")
        stream.seek(partition_start + rel)
        block = stream.read(spc * bps)
        for offset in range(0, len(block), 32):
            entry = block[offset:offset + 32]
            if entry[0] == 0:
                return {"bps": bps, "spc": spc, "fat_size": fat_size}, entries
            if entry[0] == 0xE5:
                long_parts.clear()
                continue
            attr = entry[11]
            if attr == 0x0F:
                sequence = entry[0] & 0x1F
                chars = entry[1:11] + entry[14:26] + entry[28:32]
                long_parts[sequence] = chars.decode("utf-16le", errors="ignore").replace("\uffff", "").replace("\x00", "")
                continue
            if attr & 0x08:
                long_parts.clear()
                continue
            short_base = entry[:8].decode("ascii", errors="replace").rstrip()
            short_ext = entry[8:11].decode("ascii", errors="replace").rstrip()
            short_name = short_base + ("." + short_ext if short_ext else "")
            long_name = "".join(long_parts[key] for key in sorted(long_parts)) if long_parts else short_name
            long_parts.clear()
            first = ((u16(entry, 20) << 16) | u16(entry, 26)) & 0x0FFFFFFF
            entries.append({"name": long_name, "short_name": short_name, "size": u32(entry, 28), "cluster": first, "dir": bool(attr & 0x10)})
    return {"bps": bps, "spc": spc, "fat_size": fat_size}, entries


def read_fat_file(stream, partition_start: int, partition_size: int, fs: dict, item: dict) -> bytes:
    if item["size"] == 0:
        return b""
    bps, spc, fat_size = fs["bps"], fs["spc"], fs["fat_size"]
    reserved = None
    stream.seek(partition_start)
    boot = stream.read(SECTOR)
    reserved = u16(boot, 14)
    fat_count = boot[16]
    data_start = (reserved + fat_count * fat_size) * bps
    stream.seek(partition_start + reserved * bps)
    fat = stream.read(fat_size * bps)
    result = bytearray()
    current = item["cluster"]
    seen: set[int] = set()
    while 2 <= current < len(fat) // 4 and current not in seen and len(result) < item["size"]:
        seen.add(current)
        rel = data_start + (current - 2) * spc * bps
        if rel + spc * bps > partition_size:
            raise ValueError(f"file {item['name']} points outside the boot partition")
        stream.seek(partition_start + rel)
        result.extend(stream.read(spc * bps))
        nxt = u32(fat, current * 4) & 0x0FFFFFFF
        if nxt >= 0x0FFFFFF8 or nxt == 0x0FFFFFF7 or nxt < 2:
            break
        current = nxt
    if len(result) < item["size"]:
        raise ValueError(f"truncated FAT file: {item['name']}")
    return bytes(result[:item["size"]])


def inspect(path: Path) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    size = path.stat().st_size
    with path.open("rb") as stream:
        mbr = stream.read(SECTOR)
        parts = partitions(mbr, size)
        boot = next((p for p in parts if p["type"] in FAT_TYPES), None)
        root = next((p for p in parts if p["type"] == 0x83), None)
        if boot is None:
            raise ValueError("no FAT boot partition found")
        if root is None:
            raise ValueError("no Linux root partition found")
        print(f"Image: {path.name} ({size:,} bytes)")
        print(f"Boot: partition {boot['number']}, start LBA {boot['start']}, {boot['count'] * SECTOR:,} bytes")
        print(f"Root: partition {root['number']}, start LBA {root['start']}, {root['count'] * SECTOR:,} bytes")

        fs, entries = read_root_entries(stream, boot["start"] * SECTOR, boot["count"] * SECTOR)
        names = {e["name"].casefold() for e in entries}
        short_names = {e["short_name"].casefold() for e in entries}
        expected = {"kernel8.img", "start4.elf", "bcm2711-rpi-4-b.dtb"}
        missing = sorted(name for name in expected if name not in names and name not in short_names)
        if missing:
            errors.append("missing Raspberry Pi 4 boot files: " + ", ".join(missing))
        else:
            print("Pi 4 firmware/kernel files: present")

        cmdline_entry = next((e for e in entries if e["name"].casefold() == "cmdline.txt" or e["short_name"].casefold() == "cmdline.txt"), None)
        if cmdline_entry:
            cmdline = read_fat_file(stream, boot["start"] * SECTOR, boot["count"] * SECTOR, fs, cmdline_entry).decode("utf-8", errors="replace").strip()
            root_arg = next((v for v in cmdline.split() if v.startswith("root=")), None)
            signature = mbr[440:444][::-1].hex()
            partuuid = f"{signature}-{root['number']:02x}"
            print(f"cmdline root: {root_arg or '(missing)'}; expected PARTUUID={partuuid}")
            if not root_arg or "XXXX" in root_arg:
                errors.append("cmdline.txt has a placeholder or no root device")
            elif root_arg.lower() == f"root=partuuid={partuuid}".lower():
                pass
            elif not root_arg.lower().startswith("root=uuid="):
                warnings.append("cmdline root device does not match the image's MBR PARTUUID")
        else:
            errors.append("cmdline.txt is missing")

        root_start = root["start"] * SECTOR
        stream.seek(root_start + 1024 + 56)
        magic = u16(stream.read(2), 0)
        if magic != 0xEF53:
            errors.append("ext4 superblock magic is missing at the root partition offset")
        else:
            print("Root filesystem: ext4 superblock present")
    return errors, warnings


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="path to a Raspberry Pi disk image")
    args = parser.parse_args()
    try:
        errors, warnings = inspect(args.image)
    except (OSError, ValueError, struct.error) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    for warning in warnings:
        print(f"WARNING: {warning}")
    for error in errors:
        print(f"ERROR: {error}")
    if errors:
        print("Image is not ready to flash.")
        return 1
    print("Structural checks passed. Hardware boot still needs verification.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())




