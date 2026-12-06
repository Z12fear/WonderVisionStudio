THERMALRIGHT MJOLNIR VISION STUDIO - PORTABLE EXPORT

GETTING STARTED
1. Extract the ZIP to a folder. Do not run the app from inside the ZIP.
2. Open WonderVisionStudio\WonderVisionStudio.exe.
3. Choose an image or GIF, adjust the Display and Overlay tabs, then click Start Screen.

CUSTOM OVERLAY TEXT
The Overlay tab supports these live placeholders:
  {cpu_temp}  {cpu_load}  {gpu_temp}  {gpu_load}  {clock}
Example:
  CPU {cpu_temp} C  {cpu_load}%
  GPU {gpu_temp} C  {gpu_load}%
  {clock}
Save your settings with Save Config.... Configs remember the media file path, so keep that image/GIF in place.

LIVE DIAGNOSTICS
No extra sensor app is required. CPU load comes from Windows, GPU readings come from the installed NVIDIA graphics driver, and CPU temperature appears only when the PC firmware exposes a CPU ACPI reading to Windows. The app does not install a kernel driver.
In Display > On-screen diagnostics, toggle CPU temperature, CPU load, GPU temperature, and GPU load independently. The Rotate 180 degrees option rotates the image and statistics together.

START WITH WINDOWS AND THE SYSTEM TRAY
The Display tab can start the screen when you sign in. The app starts in the system tray; use its tray icon to reopen or quit it. Leave the extracted folder in place after enabling startup.

TROUBLESHOOTING
If Windows says a Visual C++ runtime is missing, run vc_redist.x64.exe in this folder.
The app needs the Mjolnir Vision display connected over USB. Close other software that is using it.
