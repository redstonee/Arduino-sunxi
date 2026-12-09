from os.path import join

Import("env")

root = env.PioPlatform().get_package_dir("framework-arduino-sunxi")
board = env.BoardConfig()
core = join(root, "cores", board.get("build.core"))
variant = join(root, "variants", board.get("build.variant"))
system = join(root, "system")
hal = join(system, board.get("build.mcu"))

env.Append(
    LIBSOURCE_DIRS=[join(root, "libraries")],
    CPPDEFINES=[
        ("ARDUINO", 10819),
        "ARDUINO_ARCH_SUNXI",
    ],
    CPPPATH=[
        core,
        join(core, "api", "deprecated"),
        join(core, "api", "deprecated-avr-comp"),
        variant,
        system,
        hal,
        join(hal, "Core", "Inc"),
        join(hal, "Drivers", "Device", "Include"),
        join(hal, "Drivers", "R328_HAL_Driver", "Inc"),
    ],
)
# Startup, fault entry, and board MSP contain symbols that must be linked directly.
env.BuildSources("$BUILD_DIR/Startup", join(hal, "Core", "Startup"))
env.BuildSources("$BUILD_DIR/HALCore", join(hal, "Core", "Src"))
env.BuildSources("$BUILD_DIR/Core", core)
env.BuildSources("$BUILD_DIR/Variant", variant)
env.Append(
    LIBS=[env.BuildLibrary("$BUILD_DIR/HAL", join(hal, "Drivers", "R328_HAL_Driver", "Src"))]
)
