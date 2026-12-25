@echo off
setlocal
cd /d "%~dp0"
call D:\software\Visual_Stdio\VC\Auxiliary\Build\vcvars64.bat || exit /b 1
set PS=powershell.exe
where pwsh.exe >nul 2>&1 && set PS=pwsh.exe
%PS% -NoProfile -File distribution\prepare-runtime.ps1 || exit /b 1
set QT=%CD%\build\compat\5.15.2\msvc2019_64
set PATH=%QT%\bin;D:\software\Qt\Tools\CMake_64\bin;D:\software\Qt\Tools\Ninja;%PATH%
cmake -S . -B build\player -G Ninja "-DCMAKE_PREFIX_PATH=%QT%" -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build\player --clean-first || exit /b 1
if not exist app mkdir app
copy /y build\player\CloudLive.exe app || exit /b 1
for %%m in (Core Gui Widgets Network Concurrent) do copy /y "%QT%\bin\Qt5%%m.dll" app || exit /b 1
for %%m in (platforms imageformats styles) do if not exist app\%%m mkdir app\%%m
copy /y "%QT%\plugins\platforms\qwindows.dll" app\platforms
copy /y "%QT%\plugins\styles\qwindowsvistastyle.dll" app\styles
for %%m in (gif jpeg ico webp) do copy /y "%QT%\plugins\imageformats\q%%m.dll" app\imageformats
copy /y build\compat\sdk\build\native\x64\WebView2Loader.dll app
