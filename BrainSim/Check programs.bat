@echo off
rem Runs the RIDGE and ACP programs without a window and prints what happened.
cd /d "%~dp0"
echo ==== RIDGE driver scenario ====
py -3 -m brainsim --headless -q --robot robots\ridge.json --scenario scenarios\ridge_driver.json
echo.
echo ==== RIDGE autonomous scenario ====
py -3 -m brainsim --headless -q --robot robots\ridge.json --scenario scenarios\ridge_auto.json
echo.
echo ==== ACP drive scenario (blank SD card) ====
py -3 -m brainsim --headless -q --fresh-sd --robot robots\acp_test.json --scenario scenarios\acp_drive.json
pause
