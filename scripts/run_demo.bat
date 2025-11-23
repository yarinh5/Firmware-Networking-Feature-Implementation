@echo off
setlocal

set BUILD_DIR=build
if not exist "%BUILD_DIR%" (
  mkdir "%BUILD_DIR%"
)

cmake -S . -B "%BUILD_DIR%"
if errorlevel 1 (
  echo CMake configure failed.
  exit /b 1
)

cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
  echo Build failed.
  exit /b 1
)

set BIN="%BUILD_DIR%\host_app.exe"
if exist %BIN% (
  %BIN%
  exit /b %errorlevel%
)

set BINREL="%BUILD_DIR%\Release\host_app.exe"
if exist %BINREL% (
  %BINREL%
  exit /b %errorlevel%
)

echo Could not find host_app.exe
exit /b 1


