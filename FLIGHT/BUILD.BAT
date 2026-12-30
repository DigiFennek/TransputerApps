@echo off
rem Builds BIN\FLIGHT.BTL and BIN\FLIGHT.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to FLIGHT
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist flight.btl del flight.btl
if exist flight.rsc del flight.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef flight.btl /y
call make -fflight.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o flight.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist flight.btl goto failed
if not exist flight.rsc goto failed
copy flight.btl ..\bin
copy flight.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb flight.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to FLIGHT
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo FLIGHT>>..\tbfail.txt
:end
