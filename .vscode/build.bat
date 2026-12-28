@echo off
setlocal
set "ROOT=%~dp0.."
if not exist "%ROOT%\build" mkdir "%ROOT%\build"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
pushd "%ROOT%"
cl /nologo /MD /std:c++20 /EHsc /I include /I "C:\Lib\glfw\include" src\*.cpp src\*.c /Fo:build\ /Fe:build\Pac-Man-3D.exe /link /LIBPATH:"C:\Lib\glfw\lib-vc2022" glfw3.lib opengl32.lib gdi32.lib user32.lib shell32.lib
set "ERR=%ERRORLEVEL%"
if %ERR% neq 0 (
    popd
    exit /b %ERR%
)
xcopy /E /I /Y /Q "%ROOT%\assets" "%ROOT%\build\assets" >nul
if /I "%~1"=="run" (
    "%ROOT%\build\Pac-Man-3D.exe"
    set "ERR=%ERRORLEVEL%"
)
popd
exit /b %ERR%
