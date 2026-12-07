THERMALRIGHT MJOLNIR VISION STUDIO - PORTABLE EXPORT

GETTING STARTED
1. Extract this ZIP to a folder. Do not run the app from inside the ZIP.
2. Open WonderVisionStudio\WonderVisionStudio.exe.
3. Choose an image or GIF, adjust the Display and Overlay tabs, then click Start Screen.

LIVE DIAGNOSTICS
No extra sensor app is required. CPU usage and RAM come from Windows. GPU usage uses the graphics driver or Windows GPU counters. NVIDIA driver telemetry can also provide GPU temperature and video memory.
CPU temperature appears only when the PC firmware exposes a CPU thermal reading to Windows. Some desktop boards do not expose one, so the temperature may show -- C while the other readings work.
In Display > On-screen diagnostics, toggle CPU temperature, CPU usage, GPU temperature, GPU usage, RAM, and GPU memory independently. RAM and GPU memory can also be shown on the screen overlay.

FRAME RATE
In Display > Image, use Target FPS to select 1 to 20 frames per second. The default is 5 FPS to reduce USB traffic and image encoding; use a higher rate for smoother animations.

START WITH WINDOWS AND THE SYSTEM TRAY
The Display tab can start the screen when you sign in. The app starts in the system tray; use its tray icon to reopen it or quit it. Leave the extracted folder in place after enabling startup.

MOTHERBOARD LIGHTING
The Lighting tab can set a static color for a supported ASRock Polychrome v3 ARGB lighting group connected through the motherboard-sync cable. It is separate from the Mjolnir LCD display. The plain ARCTIC P12 Pro has no LEDs. The optional feature uses the signed PawnIO driver; select Install one-time driver in the app. The official installer is hash-checked before Windows shows its approval prompt. OpenRGB and ASRock Polychrome are not required.

TROUBLESHOOTING
If Windows says a Visual C++ runtime is missing, run vc_redist.x64.exe in this folder.
The app needs the Mjolnir Vision display connected over USB. Close other software that is using it.
