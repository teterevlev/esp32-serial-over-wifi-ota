@echo off
setlocal
cd /d "%~dp0\.."
python "%~dp0embed-web.py"
if errorlevel 1 (
  echo embed-web failed. Install Python 3 and ensure "python" is in PATH.
  exit /b 1
)
