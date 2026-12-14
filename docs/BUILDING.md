# Building plethron

[Back to the README](../README.md)

## Building

You need your own dump of **Pocket Monsters Stadium** (Japan, N64), as a 16 MiB `.z64` with SHA-1
`8bc8d2ff7df25b26bd0c353d2adfe83e4e3a7a87`. The ROM is not part of the build: it is read when the game starts.
The port refuses other revisions and patched or translated ROMs.

All platforms need Git, CMake 3.20 or newer, Ninja, Python 3 and Clang. GCC and MSVC are not supported.

Clone the repository with its submodule (libultraship):

```bash
git clone --recursive https://github.com/team-hippodrome/plethron.git
cd plethron
git submodule update --init --recursive   # safe to rerun; same as tools/setup.sh
```

### Windows (PowerShell)

Install [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) (the `ucrt-x86_64` zip) and
[vcpkg](https://github.com/microsoft/vcpkg); `$env:VCPKG_ROOT` should point to vcpkg. Run these from the `plethron`
folder (all of it is safe to rerun):

```powershell
$env:PATH = "C:\llvm-mingw\bin;$env:PATH"   # change to where you unpacked llvm-mingw
(Get-Command x86_64-w64-mingw32-gcc).Source  # must print a path inside llvm-mingw
$deps = "$env:USERPROFILE\vcpkg-installed-plethron"
& "$env:VCPKG_ROOT\vcpkg" install "sdl3[core,vulkan]" glew libzip nlohmann-json tinyxml2 spdlog zlib bzip2 glslang `
    --triplet x64-mingw-static --host-triplet x64-mingw-static `
    --overlay-triplets="$PWD\cmake\vcpkg-triplets" --x-install-root="$deps"
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo `
    -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-mingw-static -DVCPKG_INSTALLED_DIR="$deps" `
    -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE="$PWD/cmake/toolchain-mingw-clang.cmake"
cmake --build build-win
```

The game is `build-win\plethron.exe`.

- **The dependencies must be built with llvm-mingw too.** vcpkg's stock `x64-mingw-static` triplet uses the first
  `x86_64-w64-mingw32-gcc` on `PATH`. If that is a GCC MinGW (Strawberry Perl, MSYS2, w64devkit, ...), spdlog and fmt
  are built against libstdc++ and the game fails to link with hundreds of undefined `std::__cxx11`, `_Rb_tree` and
  `spdlog::` symbols. The overlay triplets in `cmake/vcpkg-triplets` always use llvm-mingw's clang, and configure
  stops with a clear message if it finds GCC-built libraries. The separate install folder (`$deps`) keeps them apart
  from libraries other projects built into vcpkg's own `installed` folder under the same triplet name.
- **Keep `RelWithDebInfo`.** Without a build type, vcpkg links its debug SDL3, and that version stops at startup
  with an assertion dialog.
- **Windows on ARM:** set `$env:MINGW_TRIPLE = "aarch64-w64-mingw32"`, check `aarch64-w64-mingw32-gcc` instead, and
  use the `arm64-mingw-static` triplet.

### Linux

On a distribution that packages SDL3 (Ubuntu 25.04 or newer, Debian 13, Fedora, Arch). Package names here are
Ubuntu's:

```bash
sudo apt install clang lld cmake ninja-build python3 libsdl3-dev libglew-dev libgl-dev libzip-dev libbz2-dev \
  zlib1g-dev nlohmann-json3-dev libtinyxml2-dev libspdlog-dev glslang-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build
```

The game is `build/plethron`.

- If configure fails on glslang, add `-DLUS_ENABLE_VULKAN=OFF`. You then get the OpenGL renderer only.
- The release AppImage is built differently, so that it runs on other distributions too: SDL3 from source, the
  other libraries from vcpkg, all linked statically. See the `linux` job in `.github/workflows/build.yml`.

### Running

Start the executable without arguments. The launcher asks for the Stadium ROM, then optionally a save and a Game
Boy ROM and save for each Transfer Pak. It remembers your choices for next time (hold Shift while starting to see
it again).

You can also pass the ROM directly, which skips the launcher:

```bash
build/plethron "path/to/Pocket Monsters Stadium (J).z64"
```

The N64 save is `saves/stadium.sra` in the app folder next to the executable (32 KiB, N64 byte order), so it works in emulators too. Western nicknames are
kept next to it in `stadium.sra.western`.

## Android

With the submodules initialized, use JDK 21, SDK 36, NDK 29.0.14206865 and CMake 3.31.6.
Run `cd android && ./gradlew assembleDebug` for local development. The Android, Build, Release and Nightly
workflows produce an unsigned ARM64 APK and a separate native symbol archive for release builds.
Only desktop packages are published automatically. Download `android-arm64-unsigned` from the release run,
save `android-native-symbols` for crash analysis, and sign locally with the Plethron release key.
For example, from the directory containing the downloaded APK, with Android build tools on PATH, run

```sh
apksigner sign --ks "$HOME/.android/plethron-release/plethron.p12" --ks-key-alias plethron \
  --ks-pass "file:$HOME/.android/plethron-release/password" --v4-signing-enabled false \
  --out plethron-android-arm64-v1.0.0.apk app-release-unsigned.apk
apksigner verify --print-certs plethron-android-arm64-v1.0.0.apk
```

Use the release tag in the filename. Verify the signing certificate SHA-256 digest
`579b9dbe7f5ceaeab214c1deea5695eb8084ba7017e684eba0a9fc6adbd549d4` before attaching the APK to the release.
