@echo off
rem Builds BIN\NETMAP.BTL with the occam 2 toolset (IMS D7205)
rem The worm comes from the directory TBLIB, it has to be next to NETMAP
if not exist ..\tblib\lib\tbfind.inc goto wrong
cd src
if exist netmap.btl del netmap.btl
set TBOLD=%ISEARCH%
set ISEARCH=..\..\tblib\lib\;%ISEARCH%
rem /y: without the interactive debugger, that is faster. /w: allows all of the assembler
call imakef netmap.btl /y
call oc root /t8 /h /y /w /o root.t8h
call make -fnetmap.mak
set ISEARCH=%TBOLD%
set TBOLD=
if not exist netmap.btl goto failed
copy netmap.btl ..\bin
cd ..
echo Done. Start it with: cd bin, iserver /sb netmap.btl
goto end
:wrong
echo There is no TBLIB 1.4 with the directory LIB next to NETMAP
goto tell
:failed
cd ..
echo Build failed
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo NETMAP>>..\tbfail.txt
:end
