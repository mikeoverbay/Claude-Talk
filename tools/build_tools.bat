@echo off
rem Builds the tool that makes practice speech. Only needed to teach the mouth again.
cd /d "%~dp0"
set "VS="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio with C++ was not found. It is only needed to build; the finished program is in the folder "release". & exit /b 1
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist ..\build mkdir ..\build
cl /nologo /std:c++20 /O2 /EHsc /MT /utf-8 make_speech.cpp /Fo..\build\make_speech.obj /Fe..\build\make_speech.exe
cl /nologo /std:c++20 /O2 /EHsc /W4 /MT /utf-8 features.cpp /Fo..\build\features.obj /Fe..\build\features.exe
