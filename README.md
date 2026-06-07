# CodeBrowser

CMake and C++23 project initialized with vcpkg manifest mode.

## Layout

Folders use GacUI-style PascalCase names:

```text
Source/Core
Source/Debug
Source/Cdp
Source/Server
Source/Kg
Source/Cli
Tests
```

Code naming follows the same convention family: namespaces, types, functions, and DTO fields use PascalCase; parameters and local variables use camelCase; private members use `_camelCase`.

## Build

```powershell
cmake --preset default
cmake --build --preset default
```

The default preset uses the vcpkg toolchain at:

```text
D:/Program Files/vcpkg/scripts/buildsystems/vcpkg.cmake
```
