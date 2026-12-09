#!/usr/bin/env python3
"""Initialize R328 DRAM, return to BROM FEL, then load/verify/execute the application.

Only xfel version/read/write/exec are used. No Flash commands or boot0 main.
"""

from __future__ import annotations

import argparse
import json
import math
import re
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from fel_load import invoke
from nand_image import BOOT0_SHA256, check_boot0, require, sha256, validate_elf, write_file

DDR_BASE = 0x40000000
DDR_SIZE = 0x08000000
ENTRY = 0x2C000
MAILBOX = 0x2CF00
VENDOR_STAGE = 0x28000
VENDOR_SIZE = 0x3100
VENDOR_BASE = 0x20000
VENDOR_INIT = 0x22DAD
VERIFIER_ENTRY = VENDOR_STAGE
VERIFIER_LIMIT = ENTRY
VERIFIER_TABLE = 0x30000
VERIFIER_MAGIC = 0x32335352
VERIFIER_OK = 4
BACKUP = 0x2D000
BACKUP_SIZE = 0x8000
STACK_BOTTOM = 0x35000
STACK_TOP = 0x38000
MAGIC = 0x52444446
ABI = 1
CHIP_ID = 0x00182100
SCRATCHPAD = 0x27E00
BULK_BYTES_PER_SECOND = 128 * 1024
VENDOR_SHA256 = "f685c6ce9414b9d43b23417e612e28c4e22a1a5b37e95de99e53fb9c2257ae06"
FOOTER = struct.pack(
    "<8s12I",
    b"R328DDR1",
    ENTRY,
    MAILBOX,
    VENDOR_STAGE,
    VENDOR_SIZE,
    VENDOR_BASE,
    BACKUP,
    BACKUP_SIZE,
    STACK_BOTTOM,
    STACK_TOP,
    VENDOR_INIT,
    MAGIC,
    ABI,
)
MESSAGE = struct.Struct("<4I")
VERIFIER_MESSAGE = struct.Struct("<4I32s")
VERIFIER_FOOTER = struct.pack(
    "<8s6I",
    b"R328SHA1",
    VERIFIER_ENTRY,
    MAILBOX,
    VERIFIER_TABLE,
    STACK_BOTTOM,
    STACK_TOP,
    VERIFIER_MAGIC,
)
ERRORS = {
    1: "DRAM initialization did not finish",
    3: "vendor DRAM initialization failed",
    4: "CPU0 with MMU/D-cache disabled required",
    5: "unsupported BROM stack address or loader stack overflow",
}


def prepare_vendor(data):
    require(sha256(data) == BOOT0_SHA256, "Unrecognized boot0 prebuilt SHA256")
    check_boot0(data)
    # Includes parameters, arithmetic/delay helpers, DRAM training and chip check.
    # All referenced strings outside this prefix are used only by printf.
    result = bytearray(data[:VENDOR_SIZE])
    result[0x12AC:0x12B0] = b"\x00\x20\x70\x47"  # Thumb: movs r0, #0; bx lr
    require(sha256(result) == VENDOR_SHA256, "Unexpected DRAM code extraction")
    return bytes(result)


def check_helper(data):
    require(64 <= len(data) <= MAILBOX - ENTRY, "DRAM loader exceeds code window")
    require(data[-len(FOOTER) :] == FOOTER, "Unexpected DRAM loader ABI footer")

def check_verifier(data):
    require(64 <= len(data) <= VERIFIER_LIMIT - VERIFIER_ENTRY, "DDR verifier exceeds SRAM")
    require(data.endswith(VERIFIER_FOOTER), "Unexpected DDR verifier ABI footer")


def check_application(data, origin, length):
    require(
        type(origin) is int
        and type(length) is int
        and origin % 32 == 0
        and DDR_BASE <= origin < origin + length <= DDR_BASE + DDR_SIZE,
        "Application region must fit the 128 MiB DDR window",
    )
    require(32 <= len(data) <= length, "Application BIN exceeds DDR region")
    for index, (word,) in enumerate(struct.iter_unpack("<I", data[:32])):
        require(word >> 24 == 0xEA, "Expected eight raw ARM branch vectors")
        displacement = word & 0xFFFFFF
        if displacement & 0x800000:
            displacement -= 1 << 24
        require(
            32 <= index * 4 + 8 + displacement * 4 < len(data),
            "ARM vector target outside application code",
        )


def artifact_name(name):
    require(
        isinstance(name, str) and re.fullmatch(r"[A-Za-z0-9_-]+\.bin", name),
        "Invalid artifact filename",
    )
    return name


def package(
    binary, elf, helper, helper_elf, boot0, vendor_output, manifest, origin, length,
    verifier=None, verifier_elf=None,
):
    require((verifier is None) == (verifier_elf is None), "Supply both DDR verifier BIN and ELF")
    inputs = [binary, elf, helper, helper_elf, boot0]
    binaries = [binary, helper, vendor_output]
    if verifier is not None:
        inputs.extend((verifier, verifier_elf))
        binaries.append(verifier)
    outputs = [vendor_output, manifest]
    require(
        len({path.resolve() for path in outputs}) == len(outputs)
        and not {path.resolve() for path in inputs} & {path.resolve() for path in outputs},
        "Outputs must differ from inputs",
    )
    require(
        all(
            path.resolve().parent == manifest.resolve().parent
            for path in binaries
        ),
        "Keep manifest and binaries in the same directory",
    )
    app = binary.read_bytes()
    code = helper.read_bytes()
    vendor = prepare_vendor(boot0.read_bytes())
    check_application(app, origin, length)
    validate_elf(elf.read_bytes(), origin, length, app)
    check_helper(code)
    validate_elf(helper_elf.read_bytes(), ENTRY, MAILBOX - ENTRY, code)
    blocks = [
        ("application", binary, origin, app),
        ("loader", helper, ENTRY, code),
        ("vendor", vendor_output, VENDOR_STAGE, vendor),
    ]
    if verifier is not None:
        proof = verifier.read_bytes()
        check_verifier(proof)
        validate_elf(verifier_elf.read_bytes(), VERIFIER_ENTRY, VERIFIER_LIMIT - VERIFIER_ENTRY, proof)
        blocks.append(("verifier", verifier, VERIFIER_ENTRY, proof))

    artifacts = {}
    for key, path, address, data in blocks:
        artifacts[key] = {
            "file": artifact_name(path.name),
            "address": address,
            "size": len(data),
            "sha256": sha256(data),
        }
    require(
        len({item["file"] for item in artifacts.values()}) == len(artifacts),
        "Duplicate artifact names",
    )
    report = {
        "format": "r328-fel-ddr-v1",
        "origin": origin,
        "length": length,
        "chip_id": CHIP_ID,
        "scratchpad": SCRATCHPAD,
        "boot0_sha256": BOOT0_SHA256,
        "artifacts": artifacts,
    }
    write_file(vendor_output, vendor)
    write_file(manifest, (json.dumps(report, indent=2) + "\n").encode())
    print(
        f"FEL DDR: {len(app)} application bytes at 0x{origin:08x}, "
        f"{length // 1024**2} MiB window"
    )


def load_bundle(manifest):
    report = json.loads(manifest.read_text())
    for key, expected in {
        "format": "r328-fel-ddr-v1",
        "chip_id": CHIP_ID,
        "scratchpad": SCRATCHPAD,
        "boot0_sha256": BOOT0_SHA256,
    }.items():
        require(report.get(key) == expected, f"Unexpected FEL DDR manifest: {key}")
    data = {}
    addresses = [
        ("application", report["origin"]), ("loader", ENTRY), ("vendor", VENDOR_STAGE)
    ]
    if "verifier" in report["artifacts"]:
        addresses.append(("verifier", VERIFIER_ENTRY))
    for key, address in addresses:
        item = report["artifacts"][key]
        content = (manifest.resolve().parent / artifact_name(item["file"])).read_bytes()
        require(item["address"] == address, f"Unexpected {key} address")
        require(
            len(content) == item["size"] and sha256(content) == item["sha256"],
            f"{key} differs from manifest",
        )
        data[key] = content
    check_application(data["application"], report["origin"], report["length"])
    check_helper(data["loader"])
    if "verifier" in data:
        check_verifier(data["verifier"])
    require(
        len(data["vendor"]) == VENDOR_SIZE and sha256(data["vendor"]) == VENDOR_SHA256,
        "Unrecognized extracted DRAM code",
    )
    return report, data


def check_version(xfel):
    version = invoke(xfel, "version")
    chip = re.search(r"AWUSBFEX\s+ID=0x([0-9a-fA-F]+)\b", version)
    scratch = re.search(r"scratchpad=0x([0-9a-fA-F]+)\b", version)
    require(
        chip is not None
        and int(chip.group(1), 16) == CHIP_ID
        and scratch is not None
        and int(scratch.group(1), 16) == SCRATCHPAD,
        "Expected R328 BROM FEL ID 0x00182100 and scratchpad 0x27e00",
    )


def run(manifest, xfel="xfel", dry_run=False):
    # Snapshot and validate all files before talking to USB.
    report, data = load_bundle(manifest)
    if dry_run:
        print(
            f"FEL DDR layout OK: entry 0x{report['origin']:08x}, "
            f"{len(data['application'])} bytes; no USB access"
        )
        return
    print("Enter BROM FEL, then immediately RELEASE the FEL button before downloading.", flush=True)
    started = time.monotonic()
    check_version(xfel)
    with tempfile.TemporaryDirectory(prefix="r328-fel-ddr-") as directory:
        root = Path(directory)
        snapshot, readback = root / "upload.bin", root / "readback.bin"

        def read(address, size, **options):
            readback.unlink(missing_ok=True)
            invoke(xfel, "read", hex(address), str(size), str(readback), **options)
            result = readback.read_bytes()
            require(len(result) == size, "FEL read returned an incomplete buffer")
            return result

        def write(address, content, **options):
            snapshot.write_bytes(content)
            invoke(xfel, "write", hex(address), str(snapshot), **options)

        def write_verified(address, content):
            write(address, content)
            require(
                read(address, len(content)) == content,
                "FEL readback mismatch; application NOT executed",
            )

        write_verified(VENDOR_STAGE, data["vendor"])
        write_verified(ENTRY, data["loader"])
        # Clear stale success before execution, even if a previous init returned.
        write_verified(MAILBOX, bytes(MESSAGE.size))
        try:
            invoke(xfel, "exec", hex(ENTRY))
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
            raise ValueError(
                "DRAM loader did not return to FEL; reset into BROM FEL before retrying"
            ) from error
        magic, abi, status, size_mib = MESSAGE.unpack(read(MAILBOX, MESSAGE.size))
        require(
            magic == MAGIC and abi == ABI,
            "Invalid DRAM loader result; application NOT executed",
        )
        require(status == 2, f"DRAM loader: {ERRORS.get(status, f'unknown status {status}')}")
        require(
            0 < size_mib <= DDR_SIZE // 1024**2
            and report["origin"] + report["length"] <= DDR_BASE + size_mib * 1024**2,
            f"DRAM loader reported {size_mib} MiB; application region does not fit",
        )
        check_version(xfel)
        print(
            f"DRAM initialized: {size_mib} MiB. BROM FEL returned; downloading application.",
            flush=True,
        )
        app = data["application"]
        origin = report["origin"]
        verifier = data.get("verifier")
        if verifier is not None:
            # This SRAM region held the DDR init code, which has already returned.
            write_verified(VERIFIER_ENTRY, verifier)
        # xfel itself splits memory commands into FEL requests. Keep the USB
        # handle open for the whole application in each direction.
        timeout = 20 + math.ceil(len(app) / BULK_BYTES_PER_SECOND)
        transfer_started = time.monotonic()
        write(origin, app, timeout=timeout, stream=True)
        print(f"FEL DDR write: {time.monotonic() - transfer_started:.3f} s", flush=True)
        transfer_started = time.monotonic()
        if verifier is not None:
            write_verified(MAILBOX, VERIFIER_MESSAGE.pack(VERIFIER_MAGIC, 0, origin, len(app), b""))
            invoke(xfel, "exec", hex(VERIFIER_ENTRY), timeout=timeout)
            magic, status, address, size, digest = VERIFIER_MESSAGE.unpack(
                read(MAILBOX, VERIFIER_MESSAGE.size)
            )
            require(
                (magic, status, address, size) == (VERIFIER_MAGIC, VERIFIER_OK, origin, len(app)),
                f"DDR verifier did not report success (status {status}); application NOT executed",
            )
            require(
                digest.hex() == report["artifacts"]["application"]["sha256"],
                "DDR SHA-256 mismatch; application NOT executed",
            )
            print(f"FEL DDR SHA-256: {time.monotonic() - transfer_started:.3f} s", flush=True)
            verification = "DDR SHA-256"
        else:
            require(
                read(origin, len(app), timeout=timeout, stream=True) == app,
                "FEL readback mismatch; application NOT executed",
            )
            print(f"FEL DDR readback: {time.monotonic() - transfer_started:.3f} s", flush=True)
            verification = "DDR readback"
        print(f"FEL DDR setup and upload: {time.monotonic() - started:.3f} s", flush=True)
        print(
            f"{verification} PASS: {len(app)} bytes. Executing application (FEL will stop).",
            flush=True,
        )
        try:
            invoke(xfel, "exec", hex(origin))
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
            raise ValueError(
                "Application exec disconnected or timed out; it may be running. "
                "Check application output"
            ) from error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    pack = commands.add_parser("package")
    for name in ("binary", "elf", "helper", "helper-elf", "boot0", "vendor-output", "manifest"):
        pack.add_argument("--" + name, type=Path, required=True)
    pack.add_argument("--origin", type=lambda value: int(value, 0), default=DDR_BASE)
    pack.add_argument("--length", type=lambda value: int(value, 0), default=DDR_SIZE)
    pack.add_argument("--verifier", type=Path)
    pack.add_argument("--verifier-elf", type=Path)
    load = commands.add_parser("run")
    load.add_argument("--manifest", type=Path, required=True)
    load.add_argument("--xfel", default="xfel")
    load.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    if args.command == "package":
        package(
            args.binary, args.elf, args.helper, args.helper_elf, args.boot0,
            args.vendor_output, args.manifest, args.origin, args.length,
            args.verifier, args.verifier_elf,
        )
    else:
        run(args.manifest, args.xfel, args.dry_run)


if __name__ == "__main__":
    try:
        main()
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        print(error.stdout or "", file=sys.stderr)
        print(error.stderr or "", file=sys.stderr)
        sys.exit("fel_dram: USB transfer failed; application NOT executed. Reset into FEL.")
    except (ValueError, OSError, KeyError, TypeError, struct.error) as error:
        if isinstance(error.__cause__, (subprocess.CalledProcessError, subprocess.TimeoutExpired)):
            print(error.__cause__.stdout or "", file=sys.stderr)
            print(error.__cause__.stderr or "", file=sys.stderr)
        sys.exit(f"fel_dram: {error}")
