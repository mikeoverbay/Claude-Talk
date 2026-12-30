@echo off
rem Puts build\Claude Talk new.exe in place of the open face. The words on the screen stay. First run build_new.bat.
rem Better not during a call: the face is gone for about a second.
cd /d "%~dp0"
if not exist "build\Claude Talk new.exe" echo Run build_new.bat first & exit /b 1
tasklist | findstr /i "ffmpeg.exe talk_test.exe talk_dev.exe" >nul
if not errorlevel 1 (echo A video is being made, nothing changed & exit /b 1)
if exist "build\Claude Talk old.exe" del "build\Claude Talk old.exe" || exit /b 1
move "Claude Talk.exe" "build\Claude Talk old.exe" >nul || exit /b 1
copy "build\Claude Talk new.exe" "Claude Talk.exe" >nul || (move "build\Claude Talk old.exe" "Claude Talk.exe" >nul & exit /b 1)
start "" /wait "Claude Talk.exe" --restart
if errorlevel 1 echo The new program is in place. No face was open.
exit /b 0
