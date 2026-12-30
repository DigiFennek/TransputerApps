@echo off
rem Builds BIN\IKARUS.BTL and BIN\IKARUS.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to IKARUS
if not exist ..\tblib\lib\tbexit.inc goto wrong
cd src
if exist ikarus.btl del ikarus.btl
if exist ikarus.rsc del ikarus.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /g: allows assembler
rem /u /k: without checks. Leave them out if you change something and it goes wrong
call imakef ikarus.btl /y
call oc root /t8 /h /y /g /u /k /o root.t8h
call make -fikarus.mak
call imakef worker.c8h /y
call oc worker /t8 /h /y /g /u /k /o worker.t8h
call make -fworker.mak
icollect worker.c8h /t /k /o ikarus.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist ikarus.btl goto failed
if not exist ikarus.rsc goto failed
copy ikarus.btl ..\bin
copy ikarus.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb ikarus.btl
goto end
:wrong
echo There is no TBLIB with LIB\TBEXIT.INC next to IKARUS
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo IKARUS>>..\tbfail.txt
:end
