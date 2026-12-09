#!/usr/bin/env python3
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

FRAMEWORK = Path(__file__).resolve().parents[1]
HAL = FRAMEWORK / "system" / "r328"
sys.path.append(str(HAL / "tools"))


def toolchain_command(directory, tool):
    return str(directory / ("arm-none-eabi-" + tool)) if directory else "arm-none-eabi-" + tool


def helper(args, name, folder, sources, thumb=False, flash_size=None):
    source_dir = HAL / "boot" / folder
    elf = args.build_dir / (name + ".elf")
    binary = elf.with_suffix(".bin")
    flags = [
        "-mcpu=cortex-a7",
        "-mthumb" if thumb else "-marm",
        "-mfloat-abi=soft",
        "-mno-unaligned-access",
        "-Os",
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-unwind-tables",
        "-fno-asynchronous-unwind-tables",
        "-ffunction-sections",
        "-fdata-sections",
        "-nostdlib",
        "-Wl,--gc-sections,--build-id=none,--fatal-warnings,-z,noexecstack",
    ]
    if flash_size is not None:
        flags.append(f"-DNOR_SIZE={flash_size}U")
    subprocess.run(
        [
            toolchain_command(args.toolchain, "gcc"),
            *flags,
            "-T",
            source_dir / (name + ".ld"),
            "-o",
            elf,
            *(source_dir / source for source in sources),
        ],
        check=True,
    )
    subprocess.run(
        [toolchain_command(args.toolchain, "objcopy"), "-O", "binary", elf, binary], check=True
    )
    return elf, binary


def hal_tool(script, operation, *options):
    subprocess.run(
        [sys.executable, HAL / "tools" / (script + ".py"), operation, *options], check=True
    )


def find_boot0(path):
    if path is None:
        path = HAL / "prebuilt" / "r328" / "boot0-spinand.bin"
    if not path.is_file():
        raise ValueError(f"R328 boot0 file not found: {path}")
    return path.resolve()


def dram(args):
    boot0 = find_boot0(args.boot0)
    elf, binary = helper(args, "fel_dram", "dram", ["fel_dram.S"])
    manifest = args.build_dir / "firmware-fel-ddr.json"
    application = args.binary.resolve()
    if application.parent != args.build_dir:
        staged = args.build_dir / "firmware-fel-app.bin"
        if staged.resolve() in (args.elf.resolve(), boot0):
            raise ValueError(f"Staging path overlaps an input: {staged}")
        shutil.copyfile(application, staged)
        application = staged
    hal_tool(
        "fel_dram",
        "package",
        "--binary",
        application,
        "--elf",
        args.elf,
        "--helper",
        binary,
        "--helper-elf",
        elf,
        "--boot0",
        boot0,
        "--vendor-output",
        args.build_dir / "fel-dram-vendor.bin",
        "--manifest",
        manifest,
    )
    if args.operation == "run":
        extra = ["--dry-run"] if args.dry_run else []
        hal_tool("fel_dram", "run", "--manifest", manifest, "--xfel", args.xfel, *extra)


def nor(args):
    from r328_nor import parse_flash_size

    flash_size = parse_flash_size(args.flash_size)
    helper_manifest = args.build_dir / "fel-nor-helper.json"
    helper_args = [
        "--helper-manifest",
        helper_manifest,
        "--xfel",
        args.xfel,
        "--flash-size",
        str(flash_size),
    ]
    if args.dry_run:
        helper_args.append("--dry-run")
    if args.operation != "package":
        elf, binary = helper(
            args,
            "fel_nor",
            "nor",
            ["fel_nor.c", "fel_nor_entry.S"],
            thumb=True,
            flash_size=flash_size,
        )
        hal_tool(
            "fel_nor", "package", "--binary", binary, "--elf", elf, "--manifest", helper_manifest
        )
    if args.operation == "probe":
        hal_tool("fel_nor", "probe", *helper_args)
        return

    boot0 = find_boot0(args.boot0)
    reader_elf, reader_bin = helper(
        args, "boot0_nor", "nor", ["boot0_nor.c"], thumb=True, flash_size=flash_size
    )
    image = args.build_dir / "firmware-nor.bin"
    manifest = args.build_dir / "firmware-nor.json"
    hal_tool(
        "nor_image",
        "pack",
        "--boot0",
        boot0,
        "--profile",
        HAL / "prebuilt/r328/spinor.json",
        "--flash-size",
        str(flash_size),
        "--reader",
        reader_bin,
        "--reader-elf",
        reader_elf,
        "--firmware",
        args.binary,
        "--elf",
        args.elf,
        "--boot-uart0-route",
        args.boot_uart,
        "--output",
        image,
        "--package",
        args.build_dir / "firmware.toc1",
        "--configured-boot0",
        args.build_dir / "boot0.bin",
        "--manifest",
        manifest,
    )
    if args.operation != "package":
        hal_tool("fel_nor", args.operation, *helper_args, "--image", image, "--manifest", manifest)


def main():
    parser = argparse.ArgumentParser(
        description="Package and upload R328 Arduino firmware through BROM FEL"
    )
    parser.add_argument("medium", choices=("dram", "nor"))
    parser.add_argument("operation", choices=("package", "run", "flash", "verify", "probe"))
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--elf", type=Path, help="Defaults to BUILD_DIR/firmware.elf")
    parser.add_argument("--binary", type=Path, help="Defaults to BUILD_DIR/firmware.bin")
    parser.add_argument("--toolchain", type=Path, help="GNU Arm bin directory, or use PATH")
    parser.add_argument("--boot0", type=Path, help="Override the bundled R328 boot0 image")
    parser.add_argument("--flash-size", default="8MB", help="SPI NOR capacity, e.g. 16MB")
    parser.add_argument("--boot-uart", choices=("PH0_PH1", "PB8_PB9"), default="PH0_PH1")
    parser.add_argument("--xfel", default="xfel")
    parser.add_argument(
        "--dry-run", action="store_true", help="Validate generated files without touching USB"
    )
    args = parser.parse_args()
    operations = {"dram": ("package", "run"), "nor": ("package", "probe", "verify", "flash")}
    if args.operation not in operations[args.medium]:
        parser.error(f"{args.operation} is unavailable for {args.medium}")
    args.build_dir = args.build_dir.resolve()
    args.build_dir.mkdir(parents=True, exist_ok=True)
    args.elf = args.elf or args.build_dir / "firmware.elf"
    args.binary = args.binary or args.build_dir / "firmware.bin"
    try:
        (dram if args.medium == "dram" else nor)(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"R328 FEL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
