## About

This project turns a folder on your Windows PC into an infinite filesystem inspired by the [digital Library of Babel](https://libraryofbabel.info/).

Every folder holds 3364 two-character subfolders and a single file named `file`. The path you take to reach a `file` decides its contents, and every possible file exists at exactly one path.

It uses the Windows [Projected File System](https://learn.microsoft.com/en-us/windows/win32/projfs/projected-file-system) (ProjFS), so folders and files are generated on demand as Explorer opens them.

## Requirements

- Windows 10 (1809) or later.
- ProjFS turned on. Run this once from an **administrator** PowerShell:
  ```powershell
  Enable-WindowsOptionalFeature -Online -FeatureName Client-ProjFS -NoRestart
  ```
- A C compiler: Visual Studio (Build Tools) or MinGW-w64 (for example `winget install BrechtSanders.WinLibs.POSIX.UCRT`).

## Building

With CMake:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Or directly:

```powershell
gcc -O2 -municode src\babel.c -o babel.exe     # MinGW
cl /O2 src\babel.c                             # Visual Studio developer prompt
```

## Usage

```powershell
babel mount C:\Babel
```

Open `C:\Babel` in Explorer and explore. Press Ctrl+C in the terminal to close the library. Run the same command again later to reopen it.

Windows keeps the folders and files you have opened as a cache inside the folder. To reset it, close the library and delete the folder.

## Finding specific files

```powershell
babel path C:\path\to\some.txt
```

This prints the file's location inside the library. A file containing `Hello!`, for example, is at `RH\%7\XD\_4\file`. Join it to the folder you mounted and compare the two files:

Use single quotes in PowerShell, because folder names can contain characters such as `` ` `` and `$`.

```powershell
fc.exe /b C:\path\to\some.txt 'C:\Babel\RH\%7\XD\_4\file'
```

Each folder level encodes about 1.5 bytes, so paths grow quickly. Paths over 260 characters (files over roughly 100 bytes) need [long path support](https://learn.microsoft.com/en-us/windows/win32/fileio/maximum-file-path-limitation) turned on, and Explorer still can't open them. Use PowerShell or `cmd` for those.

## Credits

Based on the ESP32-S3 USB version of this project, which was loosely built on top of RigoLigoRLC's work on [esp32s3-tusb-mtp](https://github.com/RigoLigoRLC/esp32s3-tusb-mtp).
