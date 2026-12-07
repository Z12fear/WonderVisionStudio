THERMALRIGHT WONDER VISION STUDIO - PORTABLE EXPORT

GETTING STARTED
1. Extract this ZIP to a folder. Do not run the app from inside the ZIP.
2. Open WonderVisionStudio\WonderVisionStudio.exe.
3. Choose an image or GIF, adjust Display and Overlay, then click Start Screen.

LIVE DIAGNOSTICS
No external sensor app is required. CPU usage and RAM come from Windows. GPU usage uses the installed graphics driver when available, with Windows GPU counters as a fallback. NVIDIA driver telemetry can also provide GPU temperature and video memory.
CPU temperature appears only when the PC firmware exposes a CPU ACPI reading to Windows; many desktop boards do not provide one. Temperatures use plain C text for consistent display rendering.
In Display > On-screen diagnostics, toggle CPU temperature, CPU usage, GPU temperature, GPU usage, RAM, and GPU memory independently.

FRAME RATE AND IMAGE ORIENTATION
In Display > Image, set Target FPS from 1 to 20. The default is 5 FPS to reduce work; use a higher setting for smoother animations.
The Display tab also includes 180-degree rotation, image scaling, and a fit/fill option.

START WITH WINDOWS AND THE SYSTEM TRAY
The Display tab can start the screen when you sign in. The app can start minimized to the system tray; use the tray icon to reopen it or quit it. Leave the extracted folder in place after enabling startup.

TROUBLESHOOTING
If Windows says a Visual C++ runtime is missing, run vc_redist.x64.exe in this folder.
The app needs a Thermalright Wonder Vision display connected over USB. Close other software that is using it.
