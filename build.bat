@echo off
setlocal
set "ROOT=%~dp0"
cd /d "%ROOT%"

rem Prefer the portable MSYS2 MinGW-w64 next to the project; otherwise use g++ from PATH.
if exist "%ROOT%..\_tools\msys64\mingw64\bin\g++.exe" (
    set "PATH=%ROOT%..\_tools\msys64\mingw64\bin;%PATH%"
)
where g++ >nul 2>nul
if errorlevel 1 (
    echo [ERROR] g++ not found. Install MinGW-w64 GCC ^(MSYS2^) and add it to PATH.
    exit /b 1
)
where windres >nul 2>nul
if errorlevel 1 (
    echo [ERROR] windres not found. It is part of MinGW-w64 binutils.
    exit /b 1
)

if not exist "%ROOT%bin" mkdir "%ROOT%bin"
if not exist "%ROOT%build" mkdir "%ROOT%build"

set "CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -static"
set "CORE=src\core\Person.cpp src\core\Volunteer.cpp src\core\Activity.cpp src\core\ServiceRecord.cpp src\core\Validator.cpp src\core\DataStore.cpp src\core\VolunteerService.cpp src\core\ReportWriter.cpp"

if /i "%~1"=="test" goto tests

windres app.rc -O coff -o build\app_res.o
if errorlevel 1 exit /b 1
g++ %CXXFLAGS% -mwindows -DUNICODE -D_UNICODE -Isrc src\main.cpp src\ui\MainWindow.cpp %CORE% build\app_res.o -o bin\VolunteerSystem.exe -lcomctl32 -lcomdlg32 -luxtheme -lgdi32 -luser32 -lmsimg32
if errorlevel 1 exit /b 1
echo [OK] Application: bin\VolunteerSystem.exe

if /i "%~1"=="run" goto run_app

:tests
g++ %CXXFLAGS% -Isrc tests\core_tests.cpp %CORE% -o bin\core_tests.exe
if errorlevel 1 exit /b 1
echo [OK] Tests: bin\core_tests.exe
bin\core_tests.exe
exit /b %ERRORLEVEL%

:run_app
start "" "%ROOT%bin\VolunteerSystem.exe"
exit /b 0
