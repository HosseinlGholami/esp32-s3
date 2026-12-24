# ESP-IDF development on Windows

This setup targets the **ESP32-S3** on the [ES3C28P board](../readme.md). The ESP-IDF target name is `esp32s3`. Display, touch and audio drivers are separate project dependencies.

## Open a development terminal

Double-click [ESP-IDF.cmd](../../ESP-IDF.cmd) in the project folder. It opens PowerShell in the workspace with the Espressif environment active. Closing the window ends the session. The launcher leaves the system PATH and the existing MinGW installation unchanged.

To activate an existing PowerShell terminal, run these commands from the ESP32S3 workspace root.

```powershell
. .\0-docs\system-requierment\activate.ps1
idf.py --version
xtensa-esp-elf-gcc --version
```

## System requirements and local installation

| Requirement | This computer |
|---|---|
| Windows x64 | Windows 11 Enterprise LTSC, 64-bit |
| Memory and storage | About 16 GB RAM and 39.7 GiB free on C: before setup |
| Shell for the launcher | PowerShell 7 (`pwsh.exe`) |
| Git for Windows | 2.52.0 |
| Python 3.10 or newer | 3.12.10 with an isolated ESP-IDF environment |
| ESP-IDF | v6.1.1 in `%USERPROFILE%\.espressif\esp-idf-v6.1.1` |
| Xtensa and RISC-V GCC | 15.2.0 (esp-15.2.0_20251204) |
| Build tools | CMake 4.0.3, Ninja 1.12.1 and ccache 4.12.1 |
| Debug tools | Xtensa GDB 17.1 and OpenOCD for ESP32 |
| Tools and downloads | `%USERPROFILE%\.espressif\tools` and `%USERPROFILE%\.espressif\dist` |
| Python environment | `%USERPROFILE%\.espressif\python_env\idf6.1_py3.12_env` |
| Hardware for flashing | USB-C data cable and the board's native USB port |

The memory and disk figures describe this PC. Allow extra space for compressed archives, extracted tools and each project's build directory.

The [Python package inventory](python-packages.txt) records installed versions. Use ESP-IDF's installer for dependency management.

## Verification on this PC

The launcher reported ESP-IDF v6.1.1. ESP-IDF's Python dependency check and `pip check` passed. A copy of Hello World in `%USERPROFILE%\.espressif\smoke-s3` built successfully for `esp32s3`, including the bootloader, partition table and application. No firmware was flashed.

The test used the example's default 2 MB flash setting. For a project using the ES3C28P's full memory, select 16 MB under Serial flasher config in `idf.py menuconfig` and enable octal PSRAM under Component config → ESP PSRAM. Choose a partition table that uses the space your application needs.

## Build a first project

Run this in the activated terminal from the workspace root. It copies Espressif's Hello World example only if the destination does not exist.

```powershell
if (-not (Test-Path .\hello_world)) {
    Copy-Item "$env:IDF_PATH\examples\get-started\hello_world" .\hello_world -Recurse
}
Set-Location .\hello_world
idf.py set-target esp32s3
idf.py build
```

Use `idf.py set-target` once for a new project. It resets the build configuration. For later builds, run only `idf.py build` from the directory containing the project's top-level `CMakeLists.txt`. The output is `build\hello_world.bin`. This example prints to a serial console and leaves the LCD unused.

## Optional hardware test

**Flashing replaces the factory demo.** Save a backup first if you want to restore it. For the onboard USB-C connection, run `idf.py menuconfig` and select USB Serial/JTAG as the primary console under Component config → ESP System Settings. Save, then list the ports and substitute the board's actual port for `COM7`.

```powershell
python -m serial.tools.list_ports -v
idf.py -p COM7 flash monitor
```

Press Ctrl+] to exit the monitor. If no port appears, check the data cable, hold BOOT, tap RESET and release BOOT. Check the port number again.

## Check or repair the installation

In the activated terminal, verify the dependencies with these commands.

```powershell
python "$env:IDF_PATH\tools\idf_tools.py" check-python-dependencies
python -m pip check
```

If a required tool is missing, open a fresh PowerShell window and run the SDK's installer from its own directory. It can reuse verified archives in the download cache.

```powershell
Set-Location "$HOME\.espressif\esp-idf-v6.1.1"
.\install.ps1 esp32s3
```

For a new machine, see [Espressif's Windows installation guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/windows-setup.html) and the [v6.1.1 release](https://github.com/espressif/esp-idf/releases/tag/v6.1.1). The launcher assumes the SDK directory listed above. Update [activate.ps1](activate.ps1) if you install elsewhere.
