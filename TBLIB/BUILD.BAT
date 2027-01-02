@echo off
rem Builds the demos with the occam 2 toolset (IMS D7205), from DEMO to BIN
rem   build            all of them
rem   build tbmouse    only this one, in small letters
if "%1"=="/one" goto one
if not exist lib\tbload.inc goto wrong
cd demo
set TBOLD=%ISEARCH%
set ISEARCH=..\lib\;%ISEARCH%
if exist failed.txt del failed.txt
if not "%1"=="" call ..\build.bat /one %1
if not "%1"=="" goto built
for %%d in (tbfind tbstart tbtiles tbvga tbvesa tbpost) do call ..\build.bat /one %%d
for %%d in (tbmouse tbpoint tbfont tbmenu tbesc tbsound tbmidi tbexit) do call ..\build.bat /one %%d
:built
set ISEARCH=%TBOLD%
set TBOLD=
if exist failed.txt goto failed
cd ..
echo Done. Start one with: cd bin, iserver /sb tbmouse.btl
goto end

rem One demo. If there is a second source with a W, it is the program of all other transputers
:one
echo ----- %2 -----
if exist %2.btl del %2.btl
if exist %2.rsc del %2.rsc
call imakef %2.btl /y
call make -f%2.mak
if not exist %2w.occ goto root
call imakef %2w.c8h /y
call make -f%2w.mak
icollect %2w.c8h /t /k /o %2.rsc
if not exist %2.rsc goto bad
copy %2.rsc ..\bin
:root
if not exist %2.btl goto bad
copy %2.btl ..\bin
goto end
:bad
echo %2>>failed.txt
goto end

:wrong
echo Start BUILD in the TBLIB directory
goto tell
:failed
echo Build failed:
type failed.txt
del failed.txt
cd ..
:tell
rem MAKEALL shows this list at the end
if not "%TBALL%"=="" echo TBLIB>>..\tbfail.txt
:end
