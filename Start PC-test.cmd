@echo off
cd /d "%~dp0"
if exist ".venv\Scripts\python.exe" (
    ".venv\Scripts\python.exe" PC-test.pyw
) else (
    python PC-test.pyw
)
if errorlevel 1 pause
