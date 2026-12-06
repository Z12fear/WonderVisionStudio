# Thermalright Mjolnir Vision Studio

A portable Windows app for Thermalright Mjolnir Vision displays. It shows images or GIFs, overlays selected CPU/GPU temperatures and load, and keeps its settings separate from Wonder Vision Studio.

## Mjolnir display support

The USB handshake identifies the Mjolnir Vision Pro profile as panel mode `0x07` and sub-mode `0x02`. This build sends 640×480 JPEG frames for that profile. The **Rotate 180° (image + stats)** option is in the Display tab; it is off by default to correct the upside-down image, and it rotates the image and statistics together.

The app locates the screen over USB (`87AD:70DB`) and uses WinUSB. Close other software using the display before starting the stream.

## CPU and GPU sensors

No extra sensor program is needed. CPU usage and system memory come from Windows. GPU usage uses the installed graphics driver when available, with a Windows GPU performance-counter fallback. NVIDIA driver telemetry also provides GPU temperature and video memory. The app does not bundle or install a driver.

CPU temperature is shown when the PC firmware exposes a CPU ACPI thermal reading to Windows. Many desktop boards do not expose that reading, so `-- C` may appear for CPU temperature even while the other diagnostics work. The app does not install a kernel driver to access protected CPU sensors. GPU temperature and video memory depend on NVIDIA driver telemetry.

In **Display → On-screen diagnostics**, turn CPU temperature, CPU usage, GPU temperature, GPU usage, RAM, and GPU memory on or off independently. RAM and GPU memory overlay lines are off by default to keep the display uncluttered. These choices are saved with the app config and also apply to matching tokens in custom overlay text. The **Diagnostics** tab shows the live readings and which sources are available.

## Frame rate and resource use

Use **Display → Image → Target FPS** to set the display update rate from 1 to 20 FPS. It starts at 5 FPS to reduce USB traffic and image encoding; raise it for smoother animations. The preview also skips redraws when its image has not changed, and CPU temperature polling is cached between slower firmware queries.

## Build on Windows

Install Qt 5.15.0 MSVC 2019 64-bit and Visual Studio Build Tools 2022 with the C++ build tools. The batch file uses their default install locations. In PowerShell, from the repository folder, run:

```powershell
.\build_mjolnir.bat
```

The app is written to `build_mjolnir_config\release_mjolnir\MjolnirVisionStudio.exe`. A standalone folder and ZIP are created as `MjolnirVisionStudio_Export` and `MjolnirVisionStudio_Export.zip`; the original Wonder Vision build and export paths are left alone.

## Use

1. Open `MjolnirVisionStudio.exe`.
2. Choose an image or animated GIF.
3. Use **Display** to choose diagnostics, adjust image orientation, and set the target FPS; use **Overlay** to style the text; then click **Start Screen**.
4. Save your setup with **Save Config...** if you want it to load next time.
