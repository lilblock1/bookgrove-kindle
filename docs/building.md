# Building BookGrove

## Host syntax check

On macOS with Xcode Command Line Tools or on Linux with GCC/Clang:

    make check

This uses a local FBInk API stub to check C syntax and declarations. It does not link the application and cannot prove target ABI compatibility.

## Kindle target build

The Kindle executable must be built for the target's exact CPU ABI and compatible runtime libraries. Obtain or build a Kindle-compatible hard-float cross-toolchain/sysroot, then build FBInk for that same target. Do not assume a random ARM Linux binary will run on Kindle firmware.

Example (replace all paths with your actual toolchain locations):

    make clean
    make CC=/path/to/kindlehf-gcc \
      FBINK_CFLAGS='-I/path/to/fbink/include' \
      FBINK_LIBS='-L/path/to/fbink/lib -lfbink'

The FBInk API version and compile flags must match the header/library used by the build. Keep third-party source and licensing notices when distributing binaries.

## Manual staging only

After a successful target build and before first execution:

1. Inspect the executable with file and the target toolchain's readelf.
2. Confirm dynamic dependencies are available on the device.
3. Copy it to /mnt/us/bookgrove/bin/bookgrove.
4. Inspect scripts/launch.sh; invoke it manually from the jailbreak's supported launcher.
5. Keep recovery access available and retain the stock Kindle OS.

Do not install an automatic startup hook for this alpha. Do not stop Kindle services or modify firmware, kernel, init, or recovery partitions.
