@echo off
python -B "%~dp0build.py" --prebuilt --qemulator --output "%~dp0gunner_exe" %*
if errorlevel 1 pause
