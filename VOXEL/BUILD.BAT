@echo off
rem Builds BIN\VOXEL.BTL and BIN\VOXEL.RSC with the occam 2 toolset (IMS D7205)
rem The loader comes from the directory TBLIB, it has to be next to VOXEL
if not exist ..\tblib\lib\tbload.inc goto wrong
cd src
if exist voxel.btl del voxel.btl
if exist voxel.rsc del voxel.rsc
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
call imakef voxel.btl /y
call make -fvoxel.mak
call imakef worker.c8h /y
call make -fworker.mak
icollect worker.c8h /t /k /o voxel.rsc
set ISEARCH=%TBOLD%
set TBOLD=
if not exist voxel.btl goto failed
if not exist voxel.rsc goto failed
copy voxel.btl ..\bin
copy voxel.rsc ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb voxel.btl
goto end
:wrong
echo There is no TBLIB 1.0 with the directory LIB next to VOXEL
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo VOXEL>>..\tbfail.txt
:end
