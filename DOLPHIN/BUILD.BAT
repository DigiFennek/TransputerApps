@echo off
rem Builds BIN\DOLPHIN.BTL and BIN\DOLPHIN.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB\LIB, TBLIB has to be next to DOLPHIN
if not exist ..\tblib\lib\tbexit.inc goto wrong
cd src
if exist dolphin.btl del dolphin.btl
if exist dolphin.rsc del dolphin.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef dolphin.btl /y
call make -fdolphin.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o dolphin.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist dolphin.btl goto failed
if not exist dolphin.rsc goto failed
copy dolphin.btl ..\bin
copy dolphin.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb dolphin.btl
goto end
:wrong
echo There is no new TBLIB with LIB\TBEXIT.INC next to DOLPHIN
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo DOLPHIN>>..\tbfail.txt
:end
