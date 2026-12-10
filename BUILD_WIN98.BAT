@echo off
if "%WATCOM%"=="" goto no_watcom
set PATH=%WATCOM%\BINNT;%WATCOM%\BINW;%PATH%
set INCLUDE=%WATCOM%\H;%WATCOM%\H\NT
wcl386 -q -bt=nt -w4 -we -oneatx vsa64fix.c
if errorlevel 1 goto failed
echo Built vsa64fix.exe for Windows 98 and later.
goto end
:no_watcom
echo Set WATCOM to your Open Watcom installation, then run this script again.
goto end
:failed
echo Build failed.
:end
