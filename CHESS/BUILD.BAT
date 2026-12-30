@echo off
rem Builds BIN\CHESS.BTL, BIN\CHESS.RSC and BIN\CHIEF.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to CHESS
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist chess.btl del chess.btl
if exist chess.rsc del chess.rsc
if exist chief.rsc del chief.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef chess.btl /y
call make -fchess.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o chess.rsc
call imakef chief.c8h /y
call make -fchief.mak
icollect chief.c8h /t /k /o chief.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist chess.btl goto failed
if not exist chess.rsc goto failed
if not exist chief.rsc goto failed
copy chess.btl ..\bin
copy chess.rsc ..\bin
copy chief.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb chess.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to CHESS
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo CHESS>>..\tbfail.txt
:end
