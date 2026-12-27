@echo off
setlocal
set "ROOT=%~dp0"
cd /d "%ROOT%"

rem Prefer the portable MinGW-w64 located next to the project; otherwise use g++ from PATH.
if exist "%ROOT%..\_tools\msys64\mingw64\bin\g++.exe" (
    set "PATH=%ROOT%..\_tools\msys64\mingw64\bin;%PATH%"
)
where g++ >nul 2>nul
if errorlevel 1 (
    echo [ERROR] g++ not found. Install MinGW-w64 GCC and add it to PATH.
    exit /b 1
)

if not exist "%ROOT%bin" mkdir "%ROOT%bin"
set "CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -static"
set "CORE=src\core\Person.cpp src\core\Volunteer.cpp src\core\Activity.cpp src\core\ServiceRecord.cpp src\core\Validator.cpp src\core\DataStore.cpp src\core\VolunteerService.cpp src\core\ReportWriter.cpp"

g++ %CXXFLAGS% -Isrc tests\core_tests.cpp %CORE% -o bin\core_tests.exe
if errorlevel 1 exit /b 1

if /i "%~1"=="build-only" exit /b 0
bin\core_tests.exe
exit /b %ERRORLEVEL%
