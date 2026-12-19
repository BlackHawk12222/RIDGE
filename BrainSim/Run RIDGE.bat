@echo off
rem Opens BrainSim with the RIDGE robot program (RidgePy\py\main_ridge.py).
cd /d "%~dp0"
py -3 -m brainsim --robot robots\ridge.json %*
if errorlevel 1 pause
