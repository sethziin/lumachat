@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W4 /WX /permissive- /Fo:build\updater-tests.obj tests\updater-tests.cpp build\webp\release-static\x64\lib\libwebpdecoder.lib build\webp\release-static\x64\lib\libwebpdemux.lib /link /OUT:build\updater-tests.exe
