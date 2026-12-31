@echo off
rem Builds BIN\ZOO.BTL and BIN\ZOO.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to ZOO
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist zoo.btl del zoo.btl
if exist zoo.rsc del zoo.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /g: allows assembler
rem /u /k: without checks. Leave them out if you change something and it goes wrong
call imakef zoo.btl /y
call oc places /t8 /h /y /g /u /k /o places.t8h
call oc pictures /t8 /h /y /g /u /k /o pictures.t8h
call oc root /t8 /h /y /g /u /k /o root.t8h
call make -fzoo.mak
call imakef worker.c8h /y
call oc worker /t8 /h /y /g /u /k /o worker.t8h
call make -fworker.mak
icollect worker.c8h /t /k /o zoo.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist zoo.btl goto failed
if not exist zoo.rsc goto failed
copy zoo.btl ..\bin
copy zoo.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb zoo.btl
goto end
:wrong
echo There is no TBLIB 1.1 with the directory LIB next to ZOO
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo ZOO>>..\tbfail.txt
:end
