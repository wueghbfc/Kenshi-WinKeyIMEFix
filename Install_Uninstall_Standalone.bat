@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion

title WinKeyIMEFix - Standalone Installer / Uninstaller

set "MOD_DIR=%~dp0"
if "%MOD_DIR:~-1%"=="\" set "MOD_DIR=%MOD_DIR:~0,-1%"

set "DLL_NAME=WinKeyIMEFix.dll"
set "PLUGIN_LINE=Plugin=WinKeyIMEFix"
set "KENSHI_ROOT="

if exist "%MOD_DIR%\..\..\kenshi_x64.exe" (
    for %%I in ("%MOD_DIR%\..\..") do set "KENSHI_ROOT=%%~fI"
)
if not defined KENSHI_ROOT (
    if exist "%MOD_DIR%\..\..\..\..\common\Kenshi\kenshi_x64.exe" (
        for %%I in ("%MOD_DIR%\..\..\..\..\common\Kenshi") do set "KENSHI_ROOT=%%~fI"
    )
)
if not defined KENSHI_ROOT (
    if exist "%MOD_DIR%\kenshi_x64.exe" set "KENSHI_ROOT=%MOD_DIR%"
)
if not defined KENSHI_ROOT (
    set /p "KENSHI_ROOT=Please paste Kenshi folder path (containing kenshi_x64.exe): "
    set "KENSHI_ROOT=!KENSHI_ROOT:"=!"
)
if not exist "%KENSHI_ROOT%\kenshi_x64.exe" (
    echo [ERROR] kenshi_x64.exe not found in: "%KENSHI_ROOT%"
    pause
    exit /b 1
)

set "CFG_FILE=%KENSHI_ROOT%\Plugins_x64.cfg"
set "CFG_BAK=%KENSHI_ROOT%\Plugins_x64.cfg.bak"

echo ============================================================
echo   WinKeyIMEFix - Restore Win+Space / IME Switching in Kenshi
echo   零前置独立安装/卸载工具（不修改 OIS64.dll 或 exe 本体）
echo ============================================================
echo Kenshi root : %KENSHI_ROOT%
echo.
echo   [1] Install / Update (安装或更新)
echo   [2] Uninstall        (卸载并还原 Plugins_x64.cfg)
echo   [3] Check Status     (查看状态)
echo   [0] Exit             (退出)
echo.
set "CHOICE="
set /p "CHOICE=Select [0-3]: "

if "%CHOICE%"=="1" goto :DO_INSTALL
if "%CHOICE%"=="2" goto :DO_UNINSTALL
if "%CHOICE%"=="3" goto :DO_STATUS
exit /b 0

:DO_INSTALL
if not exist "%CFG_BAK%" copy /y "%CFG_FILE%" "%CFG_BAK%" >nul
copy /y "%MOD_DIR%\%DLL_NAME%" "%KENSHI_ROOT%\%DLL_NAME%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy %DLL_NAME%. Close Kenshi and retry.
    pause
    exit /b 1
)
findstr /i /x /c:"%PLUGIN_LINE%" "%CFG_FILE%" >nul
if errorlevel 1 (
    >> "%CFG_FILE%" echo.
    >> "%CFG_FILE%" echo %PLUGIN_LINE%
    echo [OK] Added "%PLUGIN_LINE%" to Plugins_x64.cfg
) else (
    echo [INFO] "%PLUGIN_LINE%" already present in Plugins_x64.cfg
)
echo [DONE] Installed! Restart Kenshi to use Win+Space freely.
pause
exit /b 0

:DO_UNINSTALL
if exist "%KENSHI_ROOT%\%DLL_NAME%" del /f /q "%KENSHI_ROOT%\%DLL_NAME%"
if exist "%CFG_FILE%" (
    findstr /i /v /x /c:"%PLUGIN_LINE%" "%CFG_FILE%" > "%CFG_FILE%.tmp"
    move /y "%CFG_FILE%.tmp" "%CFG_FILE%" >nul
)
echo [DONE] Uninstalled WinKeyIMEFix.
pause
exit /b 0

:DO_STATUS
if exist "%KENSHI_ROOT%\%DLL_NAME%" (echo DLL in root     : INSTALLED) else (echo DLL in root     : NOT INSTALLED)
findstr /i /x /c:"%PLUGIN_LINE%" "%CFG_FILE%" >nul 2>&1
if errorlevel 1 (echo Plugins_x64.cfg : NOT REGISTERED) else (echo Plugins_x64.cfg : REGISTERED)
pause
exit /b 0
