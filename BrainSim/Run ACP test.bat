@echo off
rem Opens BrainSim with the ACPv1 test program (RidgePy\py\main_clear.py).
cd /d "%~dp0"
py -3 -m brainsim --robot robots\acp_test.json %*
if errorlevel 1 pause
