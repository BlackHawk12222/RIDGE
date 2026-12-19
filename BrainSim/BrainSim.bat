@echo off
rem Opens the BrainSim window. Pick a program and a robot file with the buttons.
cd /d "%~dp0"
py -3 -m brainsim %*
if errorlevel 1 pause
