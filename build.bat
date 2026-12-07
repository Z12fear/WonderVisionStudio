@echo off
setlocal
set "ROOT=%~dp0"
if not defined VCVARS set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined QTDIR set "QTDIR=C:\Qt\5.15.0\msvc2019_64"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VCVARS%" if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -find "VC\Auxiliary\Build\vcvars64.bat"`) do set "VCVARS=%%I"
)
set "BUILD_DIR=build_config"
set "APP_DIR=release_export4"

if not exist "%VCVARS%" goto :missing_vcvars
if not exist "%QTDIR%\bin\qmake.exe" goto :missing_qt
call "%VCVARS%" || goto :error
set "PATH=%QTDIR%\bin;%PATH%"
cd /d "%ROOT%" || goto :error
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%" || goto :error

qmake "CONFIG+=release" ..\WonderVisionStudio.pro || goto :error
if not exist "%APP_DIR%" mkdir "%APP_DIR%"
nmake -f Makefile.Release release\WonderVisionStudio.exe DESTDIR_TARGET=%APP_DIR%\WonderVisionStudio.exe || goto :error
"%QTDIR%\bin\windeployqt.exe" --release --no-translations %APP_DIR%\WonderVisionStudio.exe || goto :error

cd /d "%ROOT%" || goto :error
call "%ROOT%package_export.bat" || goto :error

echo.
echo ==== BUILD OK ====
echo App: %ROOT%%BUILD_DIR%\%APP_DIR%\WonderVisionStudio.exe
echo ZIP: %ROOT%WonderVisionStudio_Export.zip
exit /b 0

:error
echo.
echo ==== BUILD FAILED (errorlevel %errorlevel%) ====
exit /b %errorlevel%

:missing_vcvars
echo Missing Visual Studio C++ build tools: %VCVARS%
exit /b 1

:missing_qt
echo Missing Qt qmake: %QTDIR%\bin\qmake.exe
exit /b 1
