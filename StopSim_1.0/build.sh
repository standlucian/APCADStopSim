#!/bin/bash
# Configure and build StopSim against a given Geant4 install.
#
# Usage: build.sh BUILD_DIR [GEANT4_INSTALL]
#   GEANT4_INSTALL defaults to /home/lucian/geant4-v11.5-install (Geant4 11.5.0)
#   Geant4 10.4: build.sh ../StopSim_build_main_g4-10.4 /home/lucian/geant4-v10-install
#
# Works around three issues with this machine's ROOT 6.36 binary release:
#   - ROOTConfig.cmake needs policy CMP0011 (StopSim's CMakeLists asks for CMake 2.6)
#   - it lists Vdt as a dependency, which isn't installed and StopSim doesn't use
#   - it no longer sets ROOT_INCLUDE_DIR, which StopSim's CMakeLists reads
# Extra compiler flags: EXTRA_CXXFLAGS="-Wsuggest-override" build.sh DIR
set -e
src="$(cd "$(dirname "$0")" && pwd)"
build="$(realpath -m "$1")"
g4="${2:-/home/lucian/geant4-v11.5-install}"
g4dir="$(ls -d "$g4"/lib/Geant4-* "$g4"/lib/cmake/Geant4 2>/dev/null | head -1)"   # 10.x / 11.x layout
rootdir="$(root-config --prefix)"

source "$g4/bin/geant4.sh"
mkdir -p "$build"
# Injected right after project(): Vdt stand-in, plus EXTRA_CXXFLAGS. (Geant4's
# Geant4_USE_FILE overwrites CMAKE_CXX_FLAGS, so flags must go in as compile options.)
cat > "$build/no_vdt.cmake" <<EOF
if(NOT TARGET VDT::VDT)
  add_library(VDT::VDT INTERFACE IMPORTED)
endif()
add_compile_options(${EXTRA_CXXFLAGS:-})
EOF
cmake -S "$src" -B "$build" \
  -DCMAKE_PROJECT_INCLUDE="$build/no_vdt.cmake" \
  -DCMAKE_POLICY_DEFAULT_CMP0011=NEW \
  -DGeant4_DIR="$g4dir" \
  -DROOT_DIR="$rootdir/cmake" -DROOT_INCLUDE_DIR="$rootdir/include" \
  -DCMAKE_BUILD_TYPE=Release > "$build/cmake.log"
make -C "$build" -j"$(nproc)" 2>&1 | tee "$build/make.log" | grep -E 'error|warning|Built target' || true
test -x "$build/StopSim"
echo "built $build/StopSim against $g4dir"
