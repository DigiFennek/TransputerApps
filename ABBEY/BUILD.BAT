@echo off
rem Builds BIN\ABBEY.BTL and BIN\ABBEY.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB\LIB, TBLIB has to be next to ABBEY
if not exist ..\tblib\lib\tbexit.inc goto wrong
cd src
if exist abbey.btl del abbey.btl
if exist abbey.rsc del abbey.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef abbey.btl /y
call make -fabbey.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o abbey.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist abbey.btl goto failed
if not exist abbey.rsc goto failed
copy abbey.btl ..\bin
copy abbey.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb abbey.btl
goto end
:wrong
echo There is no new TBLIB with LIB\TBEXIT.INC next to ABBEY
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo ABBEY>>..\tbfail.txt
:end
