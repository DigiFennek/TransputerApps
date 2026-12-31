@echo off
rem Calls BUILD.BAT of every program. A new program: four more lines
rem Start it at the DOS prompt, not from the Norton Commander: that leaves too
rem little memory for the toolset (Not enough core)
if exist tbfail.txt del tbfail.txt
set TBALL=1
rem Only keeps room for the variables that BUILD.BAT sets
set TBOLD=xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx

if exist tblib\build.bat cd tblib
if exist build.bat echo ===== TBLIB =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist netmap\build.bat cd netmap
if exist build.bat echo ===== NETMAP =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist chipman\build.bat cd chipman
if exist build.bat echo ===== CHIPMAN =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist chess\build.bat cd chess
if exist build.bat echo ===== CHESS =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist voxel\build.bat cd voxel
if exist build.bat echo ===== VOXEL =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist flight\build.bat cd flight
if exist build.bat echo ===== FLIGHT =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist dolphin\build.bat cd dolphin
if exist build.bat echo ===== DOLPHIN =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist mandel\build.bat cd mandel
if exist build.bat echo ===== MANDEL =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist raytrace\build.bat cd raytrace
if exist build.bat echo ===== RAYTRACE =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist abbey\build.bat cd abbey
if exist build.bat echo ===== ABBEY =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist murmel\build.bat cd murmel
if exist build.bat echo ===== MURMEL =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist ikarus\build.bat cd ikarus
if exist build.bat echo ===== IKARUS =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist zoo\build.bat cd zoo
if exist build.bat echo ===== ZOO =====
if exist build.bat command /c build.bat
if exist build.bat cd ..

if exist nanollm\build.bat cd nanollm
if exist build.bat echo ===== NANOLLM =====
if exist build.bat command /c build.bat
if exist build.bat cd ..


set TBOLD=
set TBALL=
echo ===============================
if not exist tbfail.txt echo All built
if exist tbfail.txt echo FAILED:
if exist tbfail.txt type tbfail.txt
if exist tbfail.txt del tbfail.txt
