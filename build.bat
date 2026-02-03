@echo off
setlocal

:: Configuration
set VCPKG_ROOT=C:\vcpkg
set ONNX_VERSION=1.16.3
set ONNX_DIR=C:\onnxruntime
set ONNX_RUNTIME_DIR=%ONNX_DIR%\onnxruntime-win-x64-%ONNX_VERSION%

:: Check if ONNX Runtime exists
if not exist "%ONNX_RUNTIME_DIR%" (
    echo Downloading ONNX Runtime...
    mkdir %ONNX_DIR%
    cd %ONNX_DIR%
    
    powershell -Command "Invoke-WebRequest -Uri 'https://github.com/microsoft/onnxruntime/releases/download/v%ONNX_VERSION%/onnxruntime-win-x64-%ONNX_VERSION%.zip' -OutFile 'onnxruntime.zip'"
    powershell -Command "Expand-Archive -Path onnxruntime.zip -DestinationPath ."
    del onnxruntime.zip
    
    cd %~dp0
)

:: Create build directory
if not exist build mkdir build
cd build

:: Configure
cmake .. ^
    -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake ^
    -DONNXRUNTIME_ROOT=%ONNX_RUNTIME_DIR% ^
    -DCMAKE_BUILD_TYPE=Release

:: Build
cmake --build . --config Release

echo.
echo Build complete! Executables are in build\Release\
echo.
pause