# better-taskbar

**English** | [Español](README.es.md)

Change the color, opacity and blur of the Windows 11 taskbar. No UI: just a text file.

**Blur with a custom color**

![Taskbar with blur and a dark translucent color](docs/screenshots/blur-color.png)

**Blur only**

![Taskbar with blur and no color](docs/screenshots/blur.png)

**Fully transparent**

![Fully transparent taskbar](docs/screenshots/transparent.png)

## Resource usage

**Tiny footprint: the background process uses about 1 MB of private RAM and no measurable CPU when idle.**

| `better-taskbar.exe` at idle | Measured on Windows 11 26H2 |
|---|---|
| Private memory (reserved) | ~0.9 MB |
| Total working set (includes shared system DLLs) | ~5 MB |
| CPU | 0 ms over 6 s |

![Task Manager showing better-taskbar.exe at 0% CPU and 0.5 MB of memory](docs/screenshots/task-manager.png)

Task Manager shows a lower figure because it only counts the private memory currently held in RAM, while the table lists all the private memory reserved by the process.

It is native C++ with no frameworks or runtime to install, and it sleeps until it is needed. The DLL loaded into Explorer uses some additional memory there, not included in these figures.

## Status

Early version: it works, but it has only been tested on one computer (Windows 11 26H2, single monitor). Still to be tested:

- Other Windows 11 versions (22H2 and later) and other computers.
- Multiple monitors.
- Uninstalling on a real computer.

If you try any of these, please share the result in [Issues](../../issues).

## Install

1. Download `better-taskbar.zip` from [Releases](../../releases/latest).
2. Extract the whole ZIP.
3. Double-click `install.cmd`.

It does not need administrator rights, and it starts with Windows. To update, repeat these steps with the new version: your settings are kept and Explorer restarts.

Requires Windows 11 22H2 or later (x64). Close other programs that modify the taskbar first, such as TranslucentTB.

> The files are not signed and the app loads a DLL into `explorer.exe`, so Windows or your antivirus may show a warning. GitHub Actions builds the ZIP from this source code.

## Configure

Press `Win + R`, open `%LOCALAPPDATA%\better-taskbar\config.ini`, edit it and save. Changes apply instantly.

| Key | Values | Effect |
|---|---|---|
| `enabled` | `0` or `1` | `0` shows the original taskbar |
| `color_light` | `#RRGGBB` | Background color with the light theme |
| `color_dark` | `#RRGGBB` | Background color with the dark theme |
| `color` | `#RRGGBB` | Used when either of the two above is missing |
| `opacity` | `0` to `100` | `0` transparent, `100` solid |
| `blur` | `0` to `100` | Blur strength |
| `border` | `0` or `1` | `1` keeps the line along the top edge |

The color switches automatically with the Windows theme. Windows also changes the color of the text and icons, so a light color for the light theme and a dark one for the dark theme stay readable.

Updating from 0.1.0? Your `color` still applies to both themes until you add `color_light` and `color_dark`.

## Uninstall

Run `%LOCALAPPDATA%\better-taskbar\uninstall.cmd`. Explorer will restart, and your settings will be deleted too.

## Build

Install Visual Studio Build Tools 2022 with the x64 C++ compiler and the Windows 11 SDK, then run `build.bat`. The output goes to `dist`.

## How it works

`better-taskbar.exe` loads `better-taskbar.dll` into Explorer and sleeps until Explorer restarts. The DLL uses XAML Diagnostics to find the taskbar background and change it. That API was not designed for this, so a Windows update could break it.

## License

[GPL-3.0](LICENSE).
