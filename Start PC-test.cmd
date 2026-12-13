@echo off
cd /d "%~dp0"
python PC-test.pyw
if errorlevel 1 pause
