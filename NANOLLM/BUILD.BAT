@echo off
rem Builds BIN\NANOLLM.BTL and BIN\NANOLLM.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to NANOLLM
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist nanollm.btl del nanollm.btl
if exist nanollm.rsc del nanollm.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /g: allows assembler
call imakef nanollm.btl /y
call oc root /t8 /h /y /g /o root.t8h
call make -fnanollm.mak
call imakef worker.c8h /y
call oc worker /t8 /h /y /g /o worker.t8h
call make -fworker.mak
icollect worker.c8h /t /k /o nanollm.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist nanollm.btl goto failed
if not exist nanollm.rsc goto failed
copy nanollm.btl ..\bin
copy nanollm.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb nanollm.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to NANOLLM
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo NANOLLM>>..\tbfail.txt
:end
