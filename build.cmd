@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (echo Install Visual Studio Build Tools with Desktop development with C++. & exit /b 1)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "LUMA_VS=%%i"
call "%LUMA_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist build mkdir build
pushd vendor\libwebp
nmake /nologo /f Makefile.vc CFG=release-static RTLIBCFG=static ARCH=x64 OBJDIR=..\..\build\webp ..\..\build\webp\release-static\x64\lib\libwebpdecoder.lib ..\..\build\webp\release-static\x64\lib\libwebpdemux.lib
if errorlevel 1 (popd & exit /b 1)
popd
rc /nologo /fo build\app.res app.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W4 /WX /permissive- /Fo:build\main.obj main.cpp build\app.res build\webp\release-static\x64\lib\libwebpdecoder.lib build\webp\release-static\x64\lib\libwebpdemux.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:app.manifest /OUT:build\LumaChat.exe
if errorlevel 1 exit /b 1
if /i "%~1"=="test" goto tests
exit /b 0
:tests
py -3 tests\fetch-fixtures.py
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W4 /WX /permissive- /Fo:build\emote-tests.obj tests\emote-tests.cpp build\webp\release-static\x64\lib\libwebpdecoder.lib build\webp\release-static\x64\lib\libwebpdemux.lib /link /OUT:build\emote-tests.exe
if errorlevel 1 exit /b 1
build\emote-tests.exe tests\fixtures
exit /b %errorlevel%
