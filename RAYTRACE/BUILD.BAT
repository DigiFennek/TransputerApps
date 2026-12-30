@echo off
rem Builds BIN\RAYTRACE.BTL and BIN\RAYTRACE.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to RAYTRACE
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist raytrace.btl del raytrace.btl
if exist raytrace.rsc del raytrace.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /g: allows assembler
rem /u /k: without checks. Leave them out if you change something and it goes wrong
call imakef raytrace.btl /y
call oc root /t8 /h /y /g /u /k /o root.t8h
call make -fraytrace.mak
call imakef worker.c8h /y
call oc worker /t8 /h /y /g /u /k /o worker.t8h
call make -fworker.mak
icollect worker.c8h /t /k /o raytrace.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist raytrace.btl goto failed
if not exist raytrace.rsc goto failed
copy raytrace.btl ..\bin
copy raytrace.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb raytrace.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to RAYTRACE
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo RAYTRACE>>..\tbfail.txt
:end
