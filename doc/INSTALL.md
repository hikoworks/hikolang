# Build from source

## Prerequisites

- Git, CMake 3.30 or newer, Ninja, and Python 3.9 or newer.
- Clang and Clang++ with C++23 support, available as `clang` and `clang++`.
- Platform build tools:
  - Windows: Visual Studio 2022 C++ build tools; run the commands from a
    Visual Studio developer command prompt with Clang and Ninja on `PATH`.
  - macOS: Xcode command line tools. The CI build also installs Automake,
    Autoconf, Autoconf Archive, and Libtool.
  - Linux: standard C/C++ build tools and the dependencies required by vcpkg.
    CI installs Perl, Autoconf Archive, pkg-config, Ninja, and Clang 20.

CMake bootstraps the included vcpkg submodule and downloads dependencies during
configuration, so an internet connection is required for the initial build.

## Download the source code

```bash
git clone --recurse-submodules https://github.com/hikoworks/hikolang.git
cd hikolang
cmake -E make_directory vcpkg/binary-sources
```

## Build the project

Choose the commands for your platform. Building one configuration is sufficient.

### Windows x64

```bash
cmake --preset=x64-windows
cmake --build --preset=x64-windows-dbg
cmake --build --preset=x64-windows-rel
cmake --build --preset=x64-windows-rwdi
```

### Linux x64

```bash
cmake --preset=x64-linux
cmake --build --preset=x64-linux-dbg
cmake --build --preset=x64-linux-rel
```

### macOS ARM64

```bash
cmake --preset=arm64-osx
cmake --build --preset=arm64-osx-dbg
cmake --build --preset=arm64-osx-rel
cmake --build --preset=arm64-osx-rwdi
```

The suffixes `-dbg`, `-rel`, and `-rwdi` select Debug, Release, and
RelWithDebInfo respectively. The compiler is written to
`out/build/<platform>/<configuration>/hkc` (`hkc.exe` on Windows).
The project does not currently define CMake install rules.

## Combined syntax

The CMake build requires Python 3.9 or newer and regenerates
`doc/language/syntax.md` on each build. To regenerate it manually, run
`python3 scripts/extract_ebnf.py doc/language/syntax --template doc/language/syntax.md.in -o doc/language/syntax.md`
from the repository root. The script inserts Markdown syntax sections and their
reference links at the template's `@EBNF@` placeholder, adjusting relative
links for the output location. Edit the template to change the surrounding
prose.
