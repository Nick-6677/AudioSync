@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>&1
if errorlevel 1 (
    if not exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
        echo Run build.cmd from the x64 Native Tools Command Prompt for Visual Studio 2022.
        exit /b 1
    )
    call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo Select the x64 Native Tools Command Prompt.
    exit /b 1
)
set opts=/nologo /std:c++17 /utf-8 /O1 /Oi /GL /Gy /W4 /wd4100 /wd4244 /wd4267 /wd4458 /EHsc /MT /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 /guard:cf
set libs=ole32.lib oleaut32.lib taskschd.lib user32.lib shell32.lib gdi32.lib gdiplus.lib dwmapi.lib advapi32.lib uuid.lib propsys.lib delayimp.lib
set linkopts=/link /LTCG /opt:ref /opt:icf /DYNAMICBASE /NXCOMPAT /GUARD:CF /CETCOMPAT
if /i "%~1"=="test" goto :test
cl %opts% icon.cpp %libs% %linkopts% || exit /b 1
icon.exe || exit /b 1
rc /nologo app.rc || exit /b 1
cl %opts% main.cpp app.res %libs% /Fe:AudioSync.exe %linkopts% /DELAYLOAD:gdiplus.dll /DELAY:UNLOAD /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:app.manifest

exit /b %errorlevel%
:test
cl %opts% engine_test.cpp %libs% %linkopts% || exit /b 1
engine_test.exe
exit /b %errorlevel%
