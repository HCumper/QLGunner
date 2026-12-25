@echo off
python -B "%~dp0build.py" --prebuilt --run --output "%~dp0gunner_exe" %*
if errorlevel 1 pause
