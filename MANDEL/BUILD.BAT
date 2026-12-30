@echo off
rem Builds BIN\MANDEL.BTL and BIN\MANDEL.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to MANDEL
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist mandel.btl del mandel.btl
if exist mandel.rsc del mandel.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /g: allows assembler
call imakef mandel.btl /y
call make -fmandel.mak
call imakef worker.c8h /y
call oc worker /t8 /h /y /g /o worker.t8h
call make -fworker.mak
icollect worker.c8h /t /k /o mandel.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist mandel.btl goto failed
if not exist mandel.rsc goto failed
copy mandel.btl ..\bin
copy mandel.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb mandel.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to MANDEL
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo MANDEL>>..\tbfail.txt
:end
