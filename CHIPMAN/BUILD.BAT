@echo off
rem Builds BIN\CHIPMAN.BTL and BIN\CHIPMAN.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to CHIPMAN
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist chipman.btl del chipman.btl
if exist chipman.rsc del chipman.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef chipman.btl /y
call make -fchipman.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o chipman.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist chipman.btl goto failed
if not exist chipman.rsc goto failed
copy chipman.btl ..\bin
copy chipman.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb chipman.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to CHIPMAN
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo CHIPMAN>>..\tbfail.txt
:end
