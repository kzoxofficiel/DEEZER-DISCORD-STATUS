@echo off
setlocal
cd /d "%~dp0"

where cl.exe >nul 2>nul
if not errorlevel 1 goto build

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio avec les outils C++ pour Windows est introuvable.
  exit /b 1
)
set "VSINSTALL="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL (
  echo Installez Visual Studio 2022 avec la charge de travail Developpement Desktop en C++.
  exit /b 1
)
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1

:build
rc /nologo /foapp.res app.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE /Iimgui main.cpp imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_tables.cpp imgui\imgui_widgets.cpp imgui\backends\imgui_impl_win32.cpp imgui\backends\imgui_impl_dx11.cpp app.res /Fe:DeezerStatus.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib
if errorlevel 1 exit /b 1
del /q *.obj app.res >nul 2>nul
echo Compile OK: DeezerStatus.exe
