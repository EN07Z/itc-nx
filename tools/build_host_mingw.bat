@echo off
rem Build host rexglue.exe (sdk\out\win-amd64) and glslangValidator.exe (out\glslang\StandAlone) using MSYS2 UCRT64 clang++.
setlocal
set "ROOT=%~dp0.."
set "MSYS=%USERPROFILE%\msys64\ucrt64\bin"
set "MSYS_FWD=%MSYS:\=/%"
set "PY_FWD=%LOCALAPPDATA:\=/%/Programs/Python/Python313/python.exe"
set "PATH=%MSYS%;%LOCALAPPDATA%\Programs\Python\Python313;C:\Program Files\CMake\bin;%LOCALAPPDATA%\Microsoft\WinGet\Links;%PATH%"
if not exist "%ROOT%\out\host\CMakeCache.txt" (
  cmake -S "%ROOT%\sdk" -B "%ROOT%\out\host" -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER="%MSYS_FWD%/clang.exe" -DCMAKE_CXX_COMPILER="%MSYS_FWD%/clang++.exe" ^
    "-DCMAKE_C_FLAGS=-march=x86-64-v2" "-DCMAKE_CXX_FLAGS=-march=x86-64-v2" ^
    -DREXGLUE_USE_D3D12=OFF -DREXGLUE_USE_VULKAN=ON -DREXGLUE_ENABLE_TRACY=OFF ^
    -DPYTHON_EXECUTABLE=%PY_FWD% || exit /b 1
)
cmake --build "%ROOT%\out\host" --target rexglue -j 14 || exit /b 1
if not exist "%ROOT%\sdk\out\win-amd64" mkdir "%ROOT%\sdk\out\win-amd64"
copy /Y "%ROOT%\out\host\bin\rexglue.exe" "%ROOT%\sdk\out\win-amd64\rexglue.exe" >nul 2>&1 || copy /Y "%ROOT%\out\host\src\rexglue\rexglue.exe" "%ROOT%\sdk\out\win-amd64\rexglue.exe" >nul 2>&1 || (
  for /r "%ROOT%\out\host" %%F in (rexglue.exe) do copy /Y "%%F" "%ROOT%\sdk\out\win-amd64\rexglue.exe" >nul
)
if not exist "%ROOT%\out\glslang\CMakeCache.txt" (
  cmake -S "%ROOT%\sdk\thirdparty\glslang" -B "%ROOT%\out\glslang" -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER="%MSYS%/clang.exe" -DCMAKE_CXX_COMPILER="%MSYS%/clang++.exe" ^
    "-DCMAKE_C_FLAGS=-march=x86-64-v2" "-DCMAKE_CXX_FLAGS=-march=x86-64-v2" ^
    -DENABLE_OPT=OFF -DGLSLANG_TESTS=OFF -DENABLE_GLSLANG_BINARIES=ON -DENABLE_HLSL=OFF -DGLSLANG_ENABLE_INSTALL=OFF ^
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 || exit /b 1
)
cmake --build "%ROOT%\out\glslang" --target glslangValidator -j 6 || exit /b 1
