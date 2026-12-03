@echo off
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set InstallDir=%%i
)
if "%InstallDir%"=="" (
    echo Visual Studio Build Tools not found!
    pause
    exit /b 1
)
call "%InstallDir%\VC\Auxiliary\Build\vcvars32.bat"
rc /nologo resource.rc
cl /O2 /MT /EHsc main.cpp resource.res user32.lib gdi32.lib comctl32.lib /link /SUBSYSTEM:WINDOWS /OUT:ZXY6005.exe
del main.obj resource.res
echo Done! ZXY6005.exe with icon created.
pause
