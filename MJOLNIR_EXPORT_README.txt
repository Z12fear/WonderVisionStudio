THERMALRIGHT MJOLNIR VISION STUDIO - PORTABLE EXPORT

GETTING STARTED
1. Extract this ZIP to a folder. Do not run the app from inside the ZIP.
2. Open MjolnirVisionStudio\MjolnirVisionStudio.exe.
3. Choose an image or GIF, set the orientation and overlays, then click Start Screen.

CPU AND GPU DIAGNOSTICS
No extra sensor app is required. CPU usage and RAM are read from Windows. GPU usage uses the graphics driver or Windows GPU counters. NVIDIA driver telemetry also provides GPU temperature and video memory. The app does not bundle or install a driver.
CPU temperature appears only when the PC firmware exposes a CPU ACPI thermal reading to Windows. Some desktop boards do not expose one, so CPU temperature can show -- C while the other readings work.
In Display > On-screen diagnostics, toggle CPU temperature, CPU usage, GPU temperature, GPU usage, RAM, and GPU memory independently. RAM and GPU memory are optional overlay lines. These options also control matching fields in custom overlay text.
In Display > Image, use Target FPS to select 1 to 20 frames per second. It starts at 5 FPS to reduce USB traffic and image encoding; higher values make animations smoother.

START WITH WINDOWS AND THE SYSTEM TRAY
The Display tab can start the screen when you sign in. The app starts minimized to the tray; use the tray icon to reopen or quit it. Leave the extracted folder in place if you enable startup.

MOTHERBOARD LIGHTING
The Lighting tab can set a static color for a supported ASRock Polychrome v3 ARGB lighting group connected through the motherboard-sync cable. It is separate from the Mjolnir LCD display. The plain ARCTIC P12 Pro has no LEDs. The optional feature uses the signed PawnIO driver; select Install one-time driver in the app. The official installer is hash-checked before Windows shows its approval prompt. OpenRGB and ASRock Polychrome are not required.

TROUBLESHOOTING
If Windows says a Visual C++ runtime is missing, run vc_redist.x64.exe in this folder.
The app needs the Mjolnir Vision display connected over USB. Close other software that is using it.
