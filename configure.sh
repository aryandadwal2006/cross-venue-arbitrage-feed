#!/usr/bin/env bash
#
# Usage: ./configure.sh [Debug|Release]
#

# 1. Determine build type (default to Release)
BUILD_TYPE=${1:-Release}

# 2. Set vcpkg root (override by setting VCPKG_ROOT env var)
VCPKG_ROOT=${VCPKG_ROOT:-"$PWD/../vcpkg"}

echo "Configuring ArbitrageEngine..."
echo "  Build type: ${BUILD_TYPE}"
echo "  vcpkg root: ${VCPKG_ROOT}"

# 3. Create and enter build directory
mkdir -p build
cd build

# 4. Run CMake configuration
cmake .. \
    -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
    -DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

echo
echo "Configuration complete."
echo "To build, run:"
echo "  cd build && make -j$(nproc)"
