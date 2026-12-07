# Wonder Vision Studio

A standalone Windows app for Thermalright Wonder Vision displays. It shows images or GIFs, overlays selected live diagnostics, and communicates with the Wonder Vision display over its original USB protocol.

## Built-in diagnostics

No external hardware monitor is needed. CPU usage and system memory are read from Windows. GPU usage uses NVIDIA driver telemetry when available and falls back to Windows GPU performance counters. NVIDIA telemetry also provides GPU temperature and video memory. CPU temperature is available only when the PC firmware exposes an ACPI reading to Windows; the app does not install a kernel driver.

The Diagnostics tab shows CPU temperature, CPU usage, GPU temperature, GPU usage, RAM, and GPU memory. In Display > On-screen diagnostics, toggle each item independently. RAM and GPU memory can be added to the display overlay when wanted. Temperature is shown with a plain `C` so it renders consistently on the panel.

Custom overlay tokens: `{cpu_temp}`, `{cpu_load}`, `{gpu_temp}`, `{gpu_load}`, `{ram_usage}`, `{gpu_memory}`, and `{clock}`.

## Frame rate and performance

The Display tab's Target FPS slider selects 1 to 20 frames per second and starts at 5 FPS to reduce USB traffic and image encoding. Increase it for smoother animations. The app skips preview redraws when the image is unchanged, avoids caching every decoded GIF frame, uses faster scaling for animation frames, and caches CPU-temperature WMI reads between slower firmware queries.

The Display tab also keeps the image rotation option, including 180-degree rotation, and fit/fill scaling.

## Build on Windows

Install Qt 5.15 MSVC 2019 64-bit and Visual Studio Build Tools 2022. In PowerShell from the repository folder, run:

```powershell
.\build.bat
```

The portable app is written to `build_config\release_export4\WonderVisionStudio.exe`, and `WonderVisionStudio_Export.zip` contains the deployable app. A Windows GitHub Actions build also runs on pushes to `main`; download its `WonderVisionStudio-Windows-x64` artifact from the Actions run.

## Use

1. Open `WonderVisionStudio.exe`.
2. Choose an image or animated GIF.
3. Use Display to choose overlays, rotation, scaling, and frame rate; use Overlay to style the text.
4. Click Start Screen and save a config if you want these choices to load next time.

Close other software using the display before starting the stream. Keep the Wonder Vision connected to its internal USB header.
