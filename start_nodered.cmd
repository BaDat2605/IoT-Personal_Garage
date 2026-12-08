@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0"

REM Duong dan SQLite backup mac dinh (co the ghi de trong .env)
set "SQLITE_DB_PATH=%~dp0database\tram_barie_backup.db"

REM Nap bien moi truong tu file .env (neu co) de Node-RED doc qua env.get(...)
if exist "%~dp0.env" (
    for /f "usebackq tokens=1,* delims==" %%A in ("%~dp0.env") do (
        set "line=%%A"
        if not "!line!"=="" if not "!line:~0,1!"=="#" (
            set "%%A=%%B"
        )
    )
    echo [OK] Da nap cau hinh tu .env
) else (
    echo [INFO] Chua co file .env - dang dung SQLite backup: %SQLITE_DB_PATH%
)

node-red "%~dp0node-red\flow_dang_nhat_minh.json"
