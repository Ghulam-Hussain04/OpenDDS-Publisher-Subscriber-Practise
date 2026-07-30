@echo off
REM ---- EDIT THESE THREE PATHS to match your actual OpenDDS 3.13 install ----
set DDS_ROOT=C:\OpenDDS-3.13
set ACE_ROOT=%DDS_ROOT%\ACE_wrappers
set TAO_ROOT=%ACE_ROOT%\TAO

set PATH=%DDS_ROOT%\bin;%ACE_ROOT%\bin;%PATH%

echo DDS_ROOT=%DDS_ROOT%
echo ACE_ROOT=%ACE_ROOT%
echo TAO_ROOT=%TAO_ROOT%