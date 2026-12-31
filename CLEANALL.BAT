@echo off
rem Calls CLEAN.BAT of every program. A new program: four more lines

if exist tblib\clean.bat cd tblib
if exist clean.bat echo ===== TBLIB =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist netmap\clean.bat cd netmap
if exist clean.bat echo ===== NETMAP =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist chipman\clean.bat cd chipman
if exist clean.bat echo ===== CHIPMAN =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist chess\clean.bat cd chess
if exist clean.bat echo ===== CHESS =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist voxel\clean.bat cd voxel
if exist clean.bat echo ===== VOXEL =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist flight\clean.bat cd flight
if exist clean.bat echo ===== FLIGHT =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist dolphin\clean.bat cd dolphin
if exist clean.bat echo ===== DOLPHIN =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist mandel\clean.bat cd mandel
if exist clean.bat echo ===== MANDEL =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist raytrace\clean.bat cd raytrace
if exist clean.bat echo ===== RAYTRACE =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist abbey\clean.bat cd abbey
if exist clean.bat echo ===== ABBEY =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist murmel\clean.bat cd murmel
if exist clean.bat echo ===== MURMEL =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist ikarus\clean.bat cd ikarus
if exist clean.bat echo ===== IKARUS =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist zoo\clean.bat cd zoo
if exist clean.bat echo ===== ZOO =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..

if exist nanollm\clean.bat cd nanollm
if exist clean.bat echo ===== NANOLLM =====
if exist clean.bat command /c clean.bat
if exist clean.bat cd ..
