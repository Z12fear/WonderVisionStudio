@echo off
setlocal
set "ROOT=%~dp0"
set "APP_SOURCE=%ROOT%build_mjolnir_config\release_mjolnir"
set "EXPORT_ROOT=%ROOT%MjolnirVisionStudio_Export"
set "APP_ROOT=%EXPORT_ROOT%\MjolnirVisionStudio"
set "ZIP_PATH=%ROOT%MjolnirVisionStudio_Export.zip"

if not exist "%APP_SOURCE%\MjolnirVisionStudio.exe" (
    echo Missing built app: %APP_SOURCE%\MjolnirVisionStudio.exe
    exit /b 1
)
if not exist "%APP_ROOT%" mkdir "%APP_ROOT%"
copy /Y "%APP_SOURCE%\*.exe" "%APP_ROOT%\" >nul || goto :error
copy /Y "%APP_SOURCE%\*.dll" "%APP_ROOT%\" >nul || goto :error
if not exist "%ROOT%modules\SmbusI801.bin" (
    echo Missing signed Intel SMBus module. Run setup_rgb_dependencies.ps1 first.
    exit /b 1
)
if not exist "%APP_ROOT%\modules" mkdir "%APP_ROOT%\modules"
copy /Y "%ROOT%modules\SmbusI801.bin" "%APP_ROOT%\modules\" >nul || goto :error
if not exist "%APP_ROOT%\licenses" mkdir "%APP_ROOT%\licenses"
copy /Y "%ROOT%third_party\PawnIO.Modules\COPYING" "%APP_ROOT%\licenses\PawnIO.Modules-COPYING.txt" >nul || goto :error
copy /Y "%ROOT%third_party\PawnIO.Modules\SmbusI801.p" "%APP_ROOT%\licenses\SmbusI801.p" >nul || goto :error
copy /Y "%ROOT%third_party\PawnIO.Modules\NOTICE.txt" "%APP_ROOT%\licenses\PawnIO.Modules-NOTICE.txt" >nul || goto :error
for %%D in (iconengines imageformats platforms styles) do (
    if exist "%APP_SOURCE%\%%D" (
        xcopy "%APP_SOURCE%\%%D" "%APP_ROOT%\%%D\" /E /I /Y >nul
        if errorlevel 1 goto :error
    )
)
if exist "%ROOT%build_mjolnir_config\release\vc_redist.x64.exe" copy /Y "%ROOT%build_mjolnir_config\release\vc_redist.x64.exe" "%APP_ROOT%\" >nul
copy /Y "%ROOT%MJOLNIR_EXPORT_README.txt" "%EXPORT_ROOT%\README.txt" >nul || goto :error
if exist "%ZIP_PATH%" del /Q "%ZIP_PATH%"
pushd "%ROOT%"
tar -a -c -f "%ZIP_PATH%" MjolnirVisionStudio_Export || goto :error
popd
echo Export folder: %EXPORT_ROOT%
echo Export ZIP: %ZIP_PATH%
exit /b 0

:error
echo Mjolnir export packaging failed.
exit /b 1