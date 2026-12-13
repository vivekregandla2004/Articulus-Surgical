@echo off
setlocal
cd /d "%~dp0"
for /f "usebackq eol=# tokens=1,* delims==" %%A in (".env") do set "%%A=%%B"
for %%D in ("%GLUT_ROOT%") do set "GLUT_ROOT=%%~fD"
for %%D in ("%TEMP%") do set "TEMP=%%~fD"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
set "PATH=%MINGW_ROOT%\bin;%GLUT_ROOT%\bin;%PATH%"
if not exist "%TEMP%" mkdir "%TEMP%"
if not exist "build\bin" mkdir "build\bin"
if /i "%~1"=="build" goto build
if /i "%~1"=="test" goto build
if /i "%~1"=="unit" goto unit
set "VSCODE_IPC_HOOK_CLI="
call code.cmd --user-data-dir "%VSCODE_DATA%" --extensions-dir "%VSCODE_EXTENSIONS%" --new-window "%CD%"
exit /b %errorlevel%

:build
copy /y "%GLUT_ROOT%\bin\glut32.dll" build\bin\ >nul || exit /b 1
call :compile raster || exit /b 1
call :compile fit -DFIT_PROGRAM || exit /b 1
if /i "%~1"=="build" exit /b 0
build\bin\raster.exe --check || exit /b 1
build\bin\fit.exe --check || exit /b 1
echo Both OpenGL checks passed.

:unit
g++.exe -std=c++11 -m32 -Wall -Wextra -pedantic -g -Isrc tests\unit.cpp src\geometry.cpp -o build\bin\unit.exe || exit /b 1
build\bin\unit.exe
exit /b %errorlevel%

:compile
g++.exe -std=c++11 -m32 -D_STDCALL_SUPPORTED -Wall -Wextra -pedantic -g -O0 -static -isystem "%GLUT_ROOT%\include" %2 src\main.cpp src\geometry.cpp "%GLUT_ROOT%\lib\glut32.lib" -lglu32 -lopengl32 -o "build\bin\%1.exe" || exit /b 1
echo Built %1.exe
exit /b 0
