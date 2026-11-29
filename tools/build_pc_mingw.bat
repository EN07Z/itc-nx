@echo off
rem itc-nx (2026-11-27): the PC build with the MSYS2 UCRT64 clang/clang++ toolchain (no Visual Studio on this machine).
rem The base's pc_env.bat wants clang targeting the MSVC ABI; this one targets MinGW-w64, so D3D12 is off (its UI needs
rem the MSVC-only WRL headers) and Vulkan is on, which is what Renut's renderer uses anyway.
rem Usage: tools\build_pc_mingw.bat [extra cmake --build args]
rem   BUILD_DIR (env) defaults to app\out\pc; RENUT (env) = ON builds Renut's renderer in (default ON here).
setlocal
set "ROOT=%~dp0.."
set "MSYS=%USERPROFILE%\msys64\ucrt64\bin"
set "MSYS_FWD=%MSYS:\=/%"
set "PATH=%MSYS%;%PATH%"
rem plume builds its D3D12 backend on Windows too; MinGW's own d3d12.h is older than the Agility SDK headers this code
rem uses (D3D12_HEAP_TYPE_GPU_UPLOAD, dxguids.h), so the MSYS2 directx-headers package's folder is on the include path.
rem The headers are vendored in app\thirdparty\dx12_headers (from MSYS2's directx-headers) with their MSVC-only
rem struct-return branch turned on for this GNU-ABI compiler; the D3D12 backend is compiled but never selected here.
set "DXINC=%ROOT%\app\thirdparty\dx12_headers;%USERPROFILE:\=/%/msys64/ucrt64/include/dxguids"
if "%BUILD_DIR%"=="" set "BUILD_DIR=%ROOT%\app\out\pc"
if "%REXSDK_DIR%"=="" set "REXSDK_DIR=%ROOT%\sdk"
if "%RENUT%"=="" set "RENUT=ON"
if not exist "%ROOT%\app\generated\rexglue.cmake" (
  echo build_pc_mingw: no app\generated\rexglue.cmake: run tools\codegen.ps1 and post_codegen.py first
  exit /b 1
)
if not exist "%BUILD_DIR%\CMakeCache.txt" (
  cmake -S "%ROOT%\app" -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER="%MSYS_FWD%/clang.exe" -DCMAKE_CXX_COMPILER="%MSYS_FWD%/clang++.exe" ^
    "-DCMAKE_C_FLAGS=-march=x86-64-v2 -isystem %ROOT%\app\thirdparty\dx12_headers -isystem %USERPROFILE:\=/%/msys64/ucrt64/include/dxguids" "-DCMAKE_CXX_FLAGS=-march=x86-64-v2 -isystem %ROOT%\app\thirdparty\dx12_headers -isystem %USERPROFILE:\=/%/msys64/ucrt64/include/dxguids" ^
    -DREXGLUE_USE_D3D12=OFF -DREXGLUE_USE_VULKAN=ON -DREXGLUE_ENABLE_TRACY=OFF ^
    "-DREXSDK_DIR=%REXSDK_DIR%" -DBANJO_RENUT_RENDERER=%RENUT% || exit /b 1
)
cmake --build "%BUILD_DIR%" -j 14 %*
