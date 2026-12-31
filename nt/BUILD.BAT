@echo off
REM Build ANXREG.DLL (Registry Gold 1.03a for Worldgroup 3 NT)
REM Override paths via environment variables before invoking.

if "%BC5%"=="" set BC5=C:\BC5
if "%WG3INC%"=="" set WG3INC=.\vendor\inc
if "%WG3LIB%"=="" set WG3LIB=.\vendor\lib

if not exist obj mkdir obj
if not exist out mkdir out

set CFLAGS=-c -w- -3 -a4 -WM -D_RTLDLL -DGCWINNT -d -K -k- -I..\src -Iobj -I%WG3INC% -I%BC5%\INCLUDE

%BC5%\BIN\BCC32.EXE %CFLAGS% -oobj\ANXREG.OBJ ..\src\ANXREG.C
if errorlevel 1 goto fail
%BC5%\BIN\BCC32.EXE %CFLAGS% -oobj\ANXLOALK.OBJ ..\src\ANXLOALK.C
if errorlevel 1 goto fail
%BC5%\BIN\BCC32.EXE %CFLAGS% -oobj\ANXGLFIX.OBJ ..\src\ANXGLFIX.C
if errorlevel 1 goto fail
%BC5%\BIN\BCC32.EXE %CFLAGS% -oobj\ANXACT.OBJ ..\src\ANXACT.C
if errorlevel 1 goto fail
%BC5%\BIN\BCC32.EXE %CFLAGS% -oobj\ANXFE2.OBJ ..\src\ANXFE2.C
if errorlevel 1 goto fail

%BC5%\BIN\TLINK32.EXE -Tpd -ap -c -m -V3.10 %BC5%\LIB\C0D32.OBJ obj\ANXREG.OBJ obj\ANXLOALK.OBJ obj\ANXGLFIX.OBJ obj\ANXACT.OBJ obj\ANXFE2.OBJ,out\anxreg.DLL,out\ANXREG.MAP,%BC5%\LIB\CW32MTI.LIB %BC5%\LIB\IMPORT32.LIB %WG3LIB%\wgserver.lib %WG3LIB%\galgsbl.lib
if errorlevel 1 goto fail

copy /Y out\anxreg.DLL out\ANXREG.DLL >nul
echo Build succeeded: out\ANXREG.DLL
goto end

:fail
echo Build failed.
exit /b 1

:end
