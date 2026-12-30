@echo off
rem Builds "Claude Talk.exe" and then "Claude Talk Setup.exe", the installer that carries it, and puts both into the folder "release".
cd /d "%~dp0"
call "%~dp0build.bat" || exit /b 1
rc /nologo /i . /fo build\setup.res setup\setup.rc || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /W4 /MT /utf-8 setup\setup.cpp /Fobuild\setup.obj /Fe"build\Claude Talk Setup.exe" /link build\setup.res /MANIFEST:EMBED /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup || exit /b 1
if not exist release mkdir release
copy /y "Claude Talk.exe" release\ >nul || exit /b 1
copy /y "build\Claude Talk Setup.exe" release\ >nul || exit /b 1
echo Ready: release\Claude Talk Setup.exe
