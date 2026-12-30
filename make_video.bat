@echo off
rem Makes an MP4 of the face speaking a text file, silently. Drag the text file onto this, or: make_video.bat script.txt film.mp4 1280x720 mark subtitles
setlocal
if "%~1"=="" echo Drag a text file onto make_video.bat, one sentence per line, for example film_example.txt & pause & exit /b 1
where ffmpeg >nul 2>nul || (echo The program ffmpeg is missing. & pause & exit /b 1)
set "OUT=%~2" & if "%~2"=="" set "OUT=%~dpn1.mp4"
set "SIZE=%~3" & if "%~3"=="" set "SIZE=1280x720"
set "VOICE=%~4" & if "%~4"=="" set "VOICE=mark"
set "SUBS=" & if /i "%~5"=="subtitles" set "SUBS=subtitles"
if not "%~5"=="" if not defined SUBS echo The fifth word can only be: subtitles & exit /b 1
set "FACE=%~dp0Claude Talk.exe"
if not exist "%FACE%" set "FACE=%~dp0release\Claude Talk.exe"
if not exist "%FACE%" echo Claude Talk.exe is missing. & pause & exit /b 1
set "SAID=%TEMP%\claude_talk_film_%RANDOM%.txt"
start "" /wait /b "%FACE%" --film "%~f1" "%OUT%" %SIZE% %VOICE% %SUBS% > "%SAID%" 2>&1
set "BAD=%ERRORLEVEL%"
type "%SAID%" & del "%SAID%"
if not "%BAD%"=="0" (
    if "%~2"=="" pause
    exit /b 1
)
echo %OUT%
