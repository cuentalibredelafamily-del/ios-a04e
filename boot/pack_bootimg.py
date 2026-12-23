#!/usr/bin/env python3
"""Pack an Android boot image v2 (as Samsung LK on the A04e expects).

Defaults come from the A04e stock boot image (see docs/a04e.md).
"""
import argparse
import struct

PAGE = 2048
KERNEL_ADDR = 0x40080000
RAMDISK_ADDR = 0x51B00000
TAGS_ADDR = 0x47880000
OS_VERSION = 0x180001A8  # Android 12.0.0
CMDLINE = "bootopt=64S3,32N2,64N2 loop.max_part=7"


def pad(data, page=PAGE):
    return data + b"\0" * ((page - len(data) % page) % page)


def build(kernel, dtb=b"", ramdisk=b"", cmdline=CMDLINE, name=b"A04E"):
    hdr = struct.pack(
        "<8sIIIIIIIIII",  # magic + 10 u32
        b"ANDROID!",
        len(kernel), KERNEL_ADDR,
        len(ramdisk), RAMDISK_ADDR,
        0, 0,             # second size/addr
        TAGS_ADDR,
        PAGE,
        2,                # header version
        OS_VERSION,
    )
    hdr += name[:16].ljust(16, b"\0")
    hdr += cmdline.encode()[:511].ljust(512, b"\0")
    hdr += b"\0" * 32      # id
    hdr += b"\0" * 1024    # extra cmdline
    hdr += struct.pack("<I", 0)          # recovery_dtbo_size
    hdr += struct.pack("<Q", 0)          # recovery_dtbo_offset
    hdr += struct.pack("<I", 1660)       # header_size
    hdr += struct.pack("<I", len(dtb))   # dtb_size
    hdr += struct.pack("<Q", TAGS_ADDR)  # dtb_addr
    assert len(hdr) == 1660, len(hdr)
    return pad(hdr) + pad(kernel) + pad(ramdisk) + pad(dtb)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", required=True)
    ap.add_argument("--dtb")
    ap.add_argument("--ramdisk")
    ap.add_argument("--cmdline", default=CMDLINE)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    kernel = open(a.kernel, "rb").read()
    dtb = open(a.dtb, "rb").read() if a.dtb else b""
    ramdisk = open(a.ramdisk, "rb").read() if a.ramdisk else b""
    img = build(kernel, dtb, ramdisk, a.cmdline)
    with open(a.out, "wb") as f:
        f.write(img)
    print(f"{a.out}: {len(img)} bytes (kernel {len(kernel)}, ramdisk {len(ramdisk)}, dtb {len(dtb)})")


if __name__ == "__main__":
    main()
