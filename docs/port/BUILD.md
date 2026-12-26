# Building the port

The port is `port/` (CMake, C, SDL2), with the shared runtime in `runtime/` and Exhume in
`exhume/` (git submodules: `git submodule update --init`).

## Linux

    sudo apt install build-essential cmake libsdl2-dev
    cmake -S port -B build/port -DCMAKE_BUILD_TYPE=Release
    cmake --build build/port -j

`rp.py` builds its own copies, one per variant, in `build/port-VARIANT` (`--variant linux-gcc`,
`linux-clang`, `linux-asan`, `linux-ubsan`, `linux-cov`); `MD_PORT` names a ready executable instead.

## Windows, with MSYS2's MinGW-w64

1. Install MSYS2's `mingw-w64-x86_64-gcc` and `mingw-w64-x86_64-SDL2`, and a CMake (MSYS2's, or
   Windows'). `rp.py --variant win-gcc` uses MINGW64's gcc and SDL2 with UCRT64's cmake and ninja;
   `--variant win-clang` CLANG64's clang, cmake and ninja (`MD_MSYS2` names MSYS2's folder,
   default `C:\msys64`).
2. Build from PowerShell. TMP must name a folder gcc can write to: a shell that sets it to
   `C:\Windows` makes gcc fail with "Cannot create temporary file".

       $env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;" + $env:PATH
       cmake -S port -B build/win -G "MSYS Makefiles" -DCMAKE_BUILD_TYPE=Release `
             -DCMAKE_C_COMPILER=C:/msys64/mingw64/bin/gcc.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/usr/bin/make.exe `
             -DSDL2_DIR=C:/msys64/mingw64/lib/cmake/SDL2
       make -C build/win -j8

3. Copy `C:\msys64\mingw64\bin\SDL2.dll` next to `build\win\md.exe`. It is the only DLL `md.exe`
   needs besides Windows' own.

## Cross-compiling for Windows from Linux

With MinGW-w64 (`sudo apt install mingw-w64`) and SDL2's `SDL2-devel-2.x-mingw.tar.gz` from its
releases, unpacked:

    cmake -S port -B build/win -G Ninja -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_TOOLCHAIN_FILE=$PWD/port/cmake/mingw64.cmake \
          -DSDL2_DIR=/path/to/SDL2-2.x/x86_64-w64-mingw32/lib/cmake/SDL2
    cmake --build build/win

Put that SDL2's `x86_64-w64-mingw32/bin/SDL2.dll` next to `build/win/md.exe`. This is how the
release's Windows build is made (`.github/workflows/port-release.yml`).

## macOS

Xcode's command line tools and Homebrew's `cmake ninja sdl2`, then the Linux commands.

## Running

    md --data <the game folder> [--home <folder for settings and saved games>]

The game folder is remembered. It starts with `MARTIAN.EXE`, as DOS does (`md --help` lists the
options). The port's log is `mdport.log` in the home folder.

## Tests

Every build passes the same checks, against the stored DOS results and with no DOS
(`docs/REPLAY.md`):

    python3 tools/md/rp.py verify --variant linux-gcc

For a build made elsewhere, set `MD_PORT` to its executable. With DOSBox-X and the game, `rp.py
suite` checks against fresh DOS recordings instead.
