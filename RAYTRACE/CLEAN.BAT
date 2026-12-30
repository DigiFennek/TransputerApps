@echo off
rem Deletes the files that BUILD makes in SRC, BIN stays as it is
if not exist src\raytrace.pgm goto wrong
if exist src\*.t8h del src\*.t8h
if exist src\*.l8h del src\*.l8h
if exist src\*.c8h del src\*.c8h
if exist src\*.cfb del src\*.cfb
if exist src\*.clu del src\*.clu
if exist src\*.btl del src\*.btl
if exist src\*.rsc del src\*.rsc
if exist src\*.mak del src\*.mak
echo Clean
goto end
:wrong
echo Start CLEAN in the RAYTRACE directory
:end
