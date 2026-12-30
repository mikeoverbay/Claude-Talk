@echo off
rem Builds "Claude Talk.exe". "build.bat test" builds build\talk_test.exe instead, with a console, for the checks (and for make_video.bat). "build.bat dev" makes build\talk_dev.exe: the same, while a video is being made.
cd /d "%~dp0"
set "VS="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio with C++ was not found. It is only needed to build; the finished program is in the folder "release". & exit /b 1
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
set "OUT=Claude Talk.exe" & set "KIND=WINDOWS" & set "OBJ=build\talk.obj"
if "%~1"=="test" set "OUT=build\talk_test.exe" & set "KIND=CONSOLE" & set "OBJ=build\talk_test.obj"
if "%~1"=="dev" set "OUT=build\talk_dev.exe" & set "KIND=CONSOLE" & set "OBJ=build\talk_dev.obj"
rc /nologo /fo "%OBJ:.obj=.res%" properties.rc || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /W4 /MT /utf-8 main.cpp /Fo"%OBJ%" /Fe"%OUT%" /link "%OBJ:.obj=.res%" /MANIFEST:EMBED /SUBSYSTEM:%KIND% /ENTRY:mainCRTStartup
